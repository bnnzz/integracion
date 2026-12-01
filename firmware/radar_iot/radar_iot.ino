/*
 * ============================================================================
 * RADAR ULTRASÓNICO ESP32 — SKETCH PRINCIPAL DE INTEGRACIÓN
 * ============================================================================
 * Dependencias necesarias en Arduino IDE / PlatformIO:
 *   - Core oficial de ESP32 (WiFi.h, WebServer.h incluidos por defecto)
 *   - WebSockets by Markus Sattler (arduinoWebSockets)
 *
 * Cómo integrar tu circuito físico:
 *   1. Ajusta tus parámetros en `config.h` (SSID, rango, distancia de alerta, etc.).
 *   2. Mantén `SIMULATION_MODE false` en `config.h` para usar sensores reales
 *      (o cámbialo a `true` para probar la red WiFi sin sensores conectados).
 *   3. Inserta tu código de Servo, HC-SR04, LCD 16x2 I2C, LEDs y Zumbador en
 *      las zonas marcadas más abajo.
 *   4. Reemplaza cualquier `delay(x)` por `radarDelay(x)` para no congelar el WebSocket.
 * ============================================================================
 */

#include "config.h"
#include "radar_iot.h"

// <--- AQUÍ VA TU LÓGICA DE SERVO, HC-SR04, LCD, LEDs Y ZUMBADOR (includes y objetos)
// Ejemplo:
// #include <ESP32Servo.h>
// #include <LiquidCrystal_I2C.h>
// Servo miServo;
// LiquidCrystal_I2C lcd(0x27, 16, 2);

// Estado del barrido y del objeto más cercano
int   currentAngle = SWEEP_MIN_DEG;
int   sweepDir     = 1;       // +1 avanza hacia 180°, -1 regresa hacia 0°
int   closestAngle = -1;      // -1 indica que aún no hay objeto registrado
float closestDist  = -1.0f;

// Reinicia el registro del objeto más cercano
void resetClosestObject() {
  closestAngle = -1;
  closestDist  = -1.0f;
}

#if SIMULATION_MODE
// ----------------------------------------------------------------------------
// GENERADOR DE DATOS VIRTUALES (solo activo cuando SIMULATION_MODE es true)
// ----------------------------------------------------------------------------
unsigned long simTick = 0;

void readSimulatedSensor(int angle, float& outDistance, bool& outNoEcho) {
  simTick++;
  float dist = -1.0f;

  // Objeto virtual 1: zona crítica (~35°, ~20 cm -> dispara alerta roja)
  if (abs(angle - 35) <= 10) {
    dist = 19.5f + sinf(simTick * 0.05f) * 3.0f + (float)random(-4, 5) * 0.1f;
  }
  // Objeto virtual 2: zona segura (~95°, ~60 cm -> verde)
  else if (abs(angle - 95) <= 12) {
    dist = 60.0f + cosf(simTick * 0.03f) * 5.0f + (float)random(-5, 6) * 0.1f;
  }
  // Objeto virtual 3: oscila entre zona segura y crítica (~145°)
  else if (abs(angle - 145) <= 10) {
    dist = 34.0f + sinf(simTick * 0.06f) * 14.0f;
  }

  // Simular sectores abiertos sin eco o pérdidas ocasionales del sensor
  if (dist < 0.0f || dist > (float)MAX_RANGE_CM || random(0, 100) < 4) {
    outNoEcho   = true;
    outDistance = 0.0f;
  } else {
    outNoEcho   = false;
    outDistance = dist;
  }
}
#endif

void setup() {
  Serial.begin(SERIAL_BAUD);
  delay(200);

  // 1. Iniciar Access Point WiFi, Servidor HTTP y WebSocket
  initRadarIoT();

  // <--- AQUÍ VA TU LÓGICA DE SERVO, HC-SR04, LCD, LEDs Y ZUMBADOR (inicialización)
  // Ejemplo:
  // miServo.attach(PIN_SERVO);
  // miServo.write(SWEEP_MIN_DEG);
  // pinMode(PIN_TRIG, OUTPUT);
  // pinMode(PIN_ECHO, INPUT);
  // pinMode(PIN_LED_GREEN, OUTPUT);
  // pinMode(PIN_LED_RED, OUTPUT);
  // pinMode(PIN_BUZZER, OUTPUT);
  // lcd.init();
  // lcd.backlight();

#if SIMULATION_MODE
  Serial.println(F("[INFO] SIMULATION_MODE activo: enviando barrido virtual por WebSocket."));
#else
  Serial.println(F("[INFO] Modo hardware activo: listo para leer sensores reales."));
#endif
}

void loop() {
  // 2. Atender clientes HTTP y WebSocket en cada ciclo
  handleRadarIoT();

  // Atender botón "Reiniciar registro" desde la interfaz web (si se presionó)
  if (consumeRadarResetRequest()) {
    resetClosestObject();
  }

  float distance = 0.0f;
  bool  noEcho   = true;

#if SIMULATION_MODE
  // --- Barrido simulado (sin sensores conectados) ---
  readSimulatedSensor(currentAngle, distance, noEcho);
#else
  // <--- AQUÍ VA TU LÓGICA DE SERVO, HC-SR04, LCD, LEDs Y ZUMBADOR
  //
  // Paso A: Mover el servo a `currentAngle` y esperar estabilización sin bloquear:
  //   miServo.write(currentAngle);
  //   radarDelay(30);
  //
  // Paso B: Disparar pulso ultrasónico en el HC-SR04 y calcular `distance` (cm):
  //   long duration = ...;
  //   if (duration == 0) {
  //     noEcho = true;
  //     distance = 0.0f;
  //   } else {
  //     distance = (duration * 0.0343f) / 2.0f;
  //     noEcho = (distance <= 0.0f || distance > MAX_RANGE_CM);
  //   }
#endif

  // Evaluar alerta por distancia crítica
  bool alert = (!noEcho && distance <= ALERT_DISTANCE_CM);

  // Actualizar registro del objeto más cercano del barrido
  if (!noEcho && distance <= (float)MAX_RANGE_CM) {
    if (closestDist < 0.0f || distance < closestDist) {
      closestDist  = distance;
      closestAngle = currentAngle;
    }
  }

  // <--- AQUÍ VA TU LÓGICA DE SERVO, HC-SR04, LCD, LEDs Y ZUMBADOR (salidas locales)
  // Ejemplo:
  //   digitalWrite(PIN_LED_RED, alert ? HIGH : LOW);
  //   digitalWrite(PIN_LED_GREEN, alert ? LOW : HIGH);
  //   digitalWrite(PIN_BUZZER, alert ? HIGH : LOW);
  //   actualizarLCD(currentAngle, distance, noEcho, alert);

  // 3. Enviar telemetría JSON en tiempo real a todos los navegadores conectados
  sendRadarData(currentAngle, distance, noEcho, alert, closestAngle, closestDist);

  // Avanzar al siguiente ángulo (0° <-> 180°)
  currentAngle += sweepDir * SWEEP_STEP_DEG;
  if (currentAngle >= SWEEP_MAX_DEG) {
    currentAngle = SWEEP_MAX_DEG;
    sweepDir = -1;
  } else if (currentAngle <= SWEEP_MIN_DEG) {
    currentAngle = SWEEP_MIN_DEG;
    sweepDir = 1;
  }

  // Pausa entre pasos SIN congelar el servidor HTTP ni WebSocket
  radarDelay(SWEEP_DELAY_MS);
}
