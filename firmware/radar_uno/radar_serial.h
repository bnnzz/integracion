#ifndef RADAR_SERIAL_H
#define RADAR_SERIAL_H

#include <Arduino.h>
#include <math.h>

// ============================================================================
// MÓDULO SERIAL LIGERO PARA ARDUINO UNO (Cero RAM dinámica / Sin librerías)
// ============================================================================
// Diseñado para el límite de 2 KB de SRAM del ATmega328P:
//   - No usa objetos `String` ni `ArduinoJson`.
//   - Usa la macro `F(...)` para mantener los literales JSON en memoria Flash.
//   - Imprime una línea JSON compacta terminada en '\n' por el puerto USB.
//
// API pública (solo 2 funciones):
//   1. initRadarSerial(115200);
//   2. sendRadarData(angle, distance, noEcho, alert, closestAngle, closestDist);
// ============================================================================

#ifndef RADAR_MAX_RANGE_CM
  #define RADAR_MAX_RANGE_CM 100
#endif

// --- 1. Inicializar puerto Serial hacia el puente Node.js ---
inline void initRadarSerial(long baudRate = 115200) {
  Serial.begin(baudRate);
}

// --- 2. Enviar trama JSON compacta terminada en '\n' ---
// Ejemplo de salida:
// {"angle":90,"distance":45.2,"noEcho":false,"alert":false,"closestAngle":45,"closestDist":18.5,"maxRange":100}
inline void sendRadarData(int angle, float distance, bool noEcho, bool alert, int closestAngle, float closestDist) {
  if (angle < 0) angle = 0;
  if (angle > 180) angle = 180;

  bool distInvalid = noEcho || isnan(distance) || isinf(distance) || distance < 0.0f;
  bool hasClosest  = (closestAngle >= 0 && closestAngle <= 180)
                     && !isnan(closestDist) && !isinf(closestDist) && closestDist >= 0.0f;

  Serial.print(F("{\"angle\":"));
  Serial.print(angle);

  Serial.print(F(",\"distance\":"));
  if (distInvalid) {
    Serial.print(F("null"));
  } else {
    Serial.print(distance, 1);
  }

  Serial.print(F(",\"noEcho\":"));
  Serial.print(distInvalid ? F("true") : F("false"));

  Serial.print(F(",\"alert\":"));
  Serial.print((!distInvalid && alert) ? F("true") : F("false"));

  Serial.print(F(",\"closestAngle\":"));
  if (hasClosest) {
    Serial.print(closestAngle);
  } else {
    Serial.print(F("null"));
  }

  Serial.print(F(",\"closestDist\":"));
  if (hasClosest) {
    Serial.print(closestDist, 1);
  } else {
    Serial.print(F("null"));
  }

  Serial.print(F(",\"maxRange\":"));
  Serial.print(RADAR_MAX_RANGE_CM);
  Serial.print('\n');
}

#endif // RADAR_SERIAL_H
