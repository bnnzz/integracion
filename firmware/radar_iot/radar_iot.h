#ifndef RADAR_IOT_H
#define RADAR_IOT_H

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <math.h>

#include "config.h"
#include "web_interface.h"

// ============================================================================
// MÓDULO IOT PARA RADAR ULTRASÓNICO ESP32
// ============================================================================
// API pública principal:
//   1. initRadarIoT();
//   2. handleRadarIoT();
//   3. sendRadarData(angle, distance, noEcho, alert, closestAngle, closestDist);
//   + Auxiliar no bloqueante: radarDelay(ms);
//   + Auxiliar opcional: consumeRadarResetRequest();
// ============================================================================

static WebServer _radarHttpServer(WEB_PORT);
static WebSocketsServer _radarWsServer(WS_PORT);
static bool _radarResetRequested = false;

// --- Manejador interno de eventos WebSocket ---
static void _onRadarWsEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
  switch (type) {
    case WStype_CONNECTED: {
      IPAddress ip = _radarWsServer.remoteIP(num);
      Serial.printf("[WS] Cliente #%u conectado desde %u.%u.%u.%u\n",
                    num, ip[0], ip[1], ip[2], ip[3]);
      break;
    }

    case WStype_DISCONNECTED:
      Serial.printf("[WS] Cliente #%u desconectado\n", num);
      break;

    case WStype_TEXT:
      // Comando opcional desde la interfaz web: {"cmd":"resetClosest"}
      if (payload != nullptr && length > 0 && strstr((const char*)payload, "resetClosest") != nullptr) {
        _radarResetRequested = true;
        Serial.println("[WS] Solicitud de reinicio del objeto más cercano recibida.");
      }
      break;

    default:
      break;
  }
}

// --- Manejador interno de la ruta raíz HTTP ---
static void _handleRootHttp() {
  _radarHttpServer.sendHeader("Cache-Control", "no-store");
  _radarHttpServer.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
}

// --- 1. Inicializar Access Point, Servidor Web y WebSocket (llamar en setup) ---
inline void initRadarIoT() {
  WiFi.mode(WIFI_AP);

  bool apStarted = false;
  if (strlen(AP_PASSWORD) >= 8) {
    apStarted = WiFi.softAP(AP_SSID, AP_PASSWORD);
  } else {
    apStarted = WiFi.softAP(AP_SSID);
  }

  Serial.println();
  Serial.println(F("=========================================="));
  Serial.println(F("     RADAR ULTRASÓNICO ESP32 - MODO AP    "));
  Serial.println(F("=========================================="));

  if (!apStarted) {
    Serial.println(F("[ERROR] No se pudo iniciar el Access Point WiFi."));
  } else {
    IPAddress ip = WiFi.softAPIP();
    Serial.print(F("SSID WiFi : "));
    Serial.println(AP_SSID);
    Serial.print(F("Password  : "));
    Serial.println(strlen(AP_PASSWORD) >= 8 ? AP_PASSWORD : "(Red abierta)");
    Serial.print(F("IP ESP32  : "));
    Serial.println(ip);
    Serial.print(F("Interfaz  : http://"));
    Serial.print(ip);
    if (WEB_PORT != 80) {
      Serial.print(':');
      Serial.print(WEB_PORT);
    }
    Serial.println('/');
    Serial.print(F("WebSocket : ws://"));
    Serial.print(ip);
    Serial.print(':');
    Serial.print(WS_PORT);
    Serial.println('/');
  }
  Serial.println(F("=========================================="));

  // Configurar rutas HTTP
  _radarHttpServer.on("/", HTTP_GET, _handleRootHttp);
  _radarHttpServer.onNotFound([]() {
    _radarHttpServer.sendHeader("Location", "/", true);
    _radarHttpServer.send(302, "text/plain", "");
  });
  _radarHttpServer.begin();

  // Iniciar servidor WebSocket
  _radarWsServer.begin();
  _radarWsServer.onEvent(_onRadarWsEvent);
}

// --- 2. Atender peticiones HTTP y WebSocket (llamar en loop sin bloquear) ---
inline void handleRadarIoT() {
  _radarHttpServer.handleClient();
  _radarWsServer.loop();
}

// --- 3. Serializar JSON ligero con snprintf y difundir por WebSocket ---
inline void sendRadarData(int angle, float distance, bool noEcho, bool alert, int closestAngle, float closestDist) {
  // Evitar serialización innecesaria si no hay clientes WebSocket conectados
  if (_radarWsServer.connectedClients() == 0) {
    return;
  }

  // Asegurar ángulo dentro de [0, 180]
  if (angle < 0) angle = 0;
  if (angle > 180) angle = 180;

  // Normalizar campos numéricos (evitar NaN/Inf en JSON)
  bool distInvalid = noEcho || !isfinite(distance) || distance < 0.0f;
  bool hasClosest  = (closestAngle >= 0 && closestAngle <= 180) && isfinite(closestDist) && closestDist >= 0.0f;

  char distStr[16];
  if (distInvalid) {
    snprintf(distStr, sizeof(distStr), "null");
  } else {
    snprintf(distStr, sizeof(distStr), "%.1f", distance);
  }

  char closestAngleStr[12];
  char closestDistStr[16];
  if (hasClosest) {
    snprintf(closestAngleStr, sizeof(closestAngleStr), "%d", closestAngle);
    snprintf(closestDistStr, sizeof(closestDistStr), "%.1f", closestDist);
  } else {
    snprintf(closestAngleStr, sizeof(closestAngleStr), "null");
    snprintf(closestDistStr, sizeof(closestDistStr), "null");
  }

  char jsonBuf[192];
  int len = snprintf(
    jsonBuf,
    sizeof(jsonBuf),
    "{\"angle\":%d,\"distance\":%s,\"noEcho\":%s,\"alert\":%s,\"closestAngle\":%s,\"closestDist\":%s,\"maxRange\":%d}",
    angle,
    distStr,
    distInvalid ? "true" : "false",
    (!distInvalid && alert) ? "true" : "false",
    closestAngleStr,
    closestDistStr,
    MAX_RANGE_CM
  );

  if (len > 0 && len < (int)sizeof(jsonBuf)) {
    _radarWsServer.broadcastTXT(jsonBuf, (size_t)len);
  }
}

// --- Auxiliar: Reemplazo no bloqueante para delay() ---
// Úsalo en lugar de delay() para que el servidor HTTP y WebSocket no se congelen
// mientras el servo se mueve o espera entre lecturas.
inline void radarDelay(unsigned long ms) {
  unsigned long start = millis();
  while ((unsigned long)(millis() - start) < ms) {
    handleRadarIoT();
    delay(1); // Permite que el RTOS del ESP32 atienda WiFi y evita reinicios por WDT
  }
}

// --- Auxiliar opcional: Detecta si el usuario pulsó "Reiniciar registro" en la web ---
inline bool consumeRadarResetRequest() {
  if (_radarResetRequested) {
    _radarResetRequested = false;
    return true;
  }
  return false;
}

#endif // RADAR_IOT_H
