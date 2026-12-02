/*
 * ============================================================================
 * RADAR ULTRASÓNICO — ARDUINO UNO + PUENTE SERIAL-A-WEBSOCKET
 * ============================================================================
 * Este sketch demuestra cómo integrar tu circuito físico (Servo, HC-SR04,
 * LCD 16x2 I2C, LEDs y Zumbador) con la interfaz web en tiempo real usando
 * únicamente el cable USB del Arduino UNO.
 *
 * Pasos rápidos:
 *   1. Con `SIMULATION_MODE true` puedes subir este sketch al Arduino UNO
 *      sin sensores conectados para probar el envío JSON por USB.
 *   2. Cuando integres tu circuito físico, cambia `SIMULATION_MODE` a `false`
 *      y pega tu lógica en las secciones marcadas.
 *   3. Cierra el Monitor Serial de Arduino IDE antes de ejecutar `npm start`
 *      en la carpeta `server/` para no bloquear el puerto COM.
 * ============================================================================
 */

// Cambia a `false` cuando conectes el servo, HC-SR04, LCD, LEDs y zumbador
#define SIMULATION_MODE     true

// Parámetros del radar
#define RADAR_MAX_RANGE_CM  100    // Rango máximo mostrado en el radar (cm)
#define ALERT_DISTANCE_CM   25.0f  // Distancia crítica para alerta roja (cm)
#define SWEEP_STEP_DEG      5      // Paso del servo (grados)
#define SWEEP_DELAY_MS      100    // Pausa entre pasos del servo (ms)

#include "radar_serial.h"

// <--- AQUÍ VA TU CÓDIGO ACTUAL DE SERVO, HC-SR04, LCD, LEDs Y ZUMBADOR (includes y pines)
// Ejemplo:
// #include <Servo.h>
// #include <Wire.h>
// #include <LiquidCrystal_I2C.h>
//
// const int PIN_SERVO     = 9;
// const int PIN_TRIG      = 10;
// const int PIN_ECHO      = 11;
// const int PIN_LED_GREEN = 6;
// const int PIN_LED_RED   = 7;
// const int PIN_BUZZER    = 8;
//
// Servo miServo;
// LiquidCrystal_I2C lcd(0x27, 16, 2);

int   currentAngle = 0;
int   sweepDir     = 1;      // +1: 0° -> 180°, -1: 180° -> 0°
int   closestAngle = -1;     // -1 indica sin registro aún
float closestDist  = -1.0f;

#if SIMULATION_MODE
unsigned long simTick = 0;

void readSimulatedSensor(int angle, float &outDistance, bool &outNoEcho) {
  simTick++;
  float dist = -1.0f;

  // Objeto virtual 1 en zona crítica (alerta roja)
  if (abs(angle - 35) <= 10) {
    dist = 19.0f + sin(simTick * 0.06f) * 3.0f;
  }
  // Objeto virtual 2 en zona libre (verde)
  else if (abs(angle - 95) <= 12) {
    dist = 58.0f + cos(simTick * 0.04f) * 5.0f;
  }
  // Objeto virtual 3 oscilante (entra y sale de zona crítica)
  else if (abs(angle - 145) <= 9) {
    dist = 32.0f + sin(simTick * 0.07f) * 12.0f;
  }

  if (dist < 0.0f || dist > (float)RADAR_MAX_RANGE_CM || random(0, 100) < 4) {
    outNoEcho   = true;
    outDistance = 0.0f;
  } else {
    outNoEcho   = false;
    outDistance = dist;
  }
}
#endif

void setup() {
  // 1. Iniciar comunicación Serial hacia el servidor puente en PC
  initRadarSerial(115200);

  // <--- AQUÍ VA TU CÓDIGO ACTUAL DE SERVO, HC-SR04, LCD, LEDs Y ZUMBADOR (setup)
  // miServo.attach(PIN_SERVO);
  // miServo.write(0);
  // pinMode(PIN_TRIG, OUTPUT);
  // pinMode(PIN_ECHO, INPUT);
  // pinMode(PIN_LED_GREEN, OUTPUT);
  // pinMode(PIN_LED_RED, OUTPUT);
  // pinMode(PIN_BUZZER, OUTPUT);
  // lcd.init();
  // lcd.backlight();
}

void loop() {
  // Si el servidor puente solicita reiniciar el objeto más cercano ("R\n")
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == 'R' || c == 'r') {
      closestAngle = -1;
      closestDist  = -1.0f;
    }
  }

  float distance = 0.0f;
  bool  noEcho   = true;

#if SIMULATION_MODE
  readSimulatedSensor(currentAngle, distance, noEcho);
#else
  // <--- AQUÍ VA TU CÓDIGO ACTUAL DE SERVO, HC-SR04, LCD, LEDs Y ZUMBADOR (lectura)
  //
  // miServo.write(currentAngle);
  // delay(30);
  //
  // digitalWrite(PIN_TRIG, LOW);
  // delayMicroseconds(2);
  // digitalWrite(PIN_TRIG, HIGH);
  // delayMicroseconds(10);
  // digitalWrite(PIN_TRIG, LOW);
  //
  // unsigned long duration = pulseIn(PIN_ECHO, HIGH, 25000UL); // timeout ~25 ms
  // if (duration == 0) {
  //   noEcho = true;
  //   distance = 0.0f;
  // } else {
  //   distance = (duration * 0.0343f) / 2.0f;
  //   noEcho = (distance <= 0.0f || distance > (float)RADAR_MAX_RANGE_CM);
  // }
#endif

  bool alert = (!noEcho && distance <= ALERT_DISTANCE_CM);

  // Actualizar objeto más cercano del barrido
  if (!noEcho && distance <= (float)RADAR_MAX_RANGE_CM) {
    if (closestDist < 0.0f || distance < closestDist) {
      closestDist  = distance;
      closestAngle = currentAngle;
    }
  }

  // <--- AQUÍ VA TU CÓDIGO ACTUAL DE SERVO, HC-SR04, LCD, LEDs Y ZUMBADOR (salidas)
  // digitalWrite(PIN_LED_RED, alert ? HIGH : LOW);
  // digitalWrite(PIN_LED_GREEN, alert ? LOW : HIGH);
  // digitalWrite(PIN_BUZZER, alert ? HIGH : LOW);
  // actualizarLCD(currentAngle, distance, noEcho, alert);

  // 2. Enviar telemetría JSON al puente Node.js por USB
  sendRadarData(currentAngle, distance, noEcho, alert, closestAngle, closestDist);

  // Avanzar barrido (0° <-> 180°)
  currentAngle += sweepDir * SWEEP_STEP_DEG;
  if (currentAngle >= 180) {
    currentAngle = 180;
    sweepDir = -1;
  } else if (currentAngle <= 0) {
    currentAngle = 0;
    sweepDir = 1;
  }

  delay(SWEEP_DELAY_MS);
}
