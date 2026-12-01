#ifndef RADAR_CONFIG_H
#define RADAR_CONFIG_H

// ============================================================================
// CONFIGURACIÓN DEL RADAR ULTRASÓNICO ESP32 (ÚNICO ARCHIVO A EDITAR)
// ============================================================================

// --- 1. Red WiFi en modo Access Point (sin internet) ---
#define AP_SSID           "Mi_Radar_ESP32"
#define AP_PASSWORD       "12345678"   // Mínimo 8 caracteres para WPA2 (o "" para red abierta)
#define WEB_PORT          80           // Puerto del servidor HTTP (interfaz web)
#define WS_PORT           81           // Puerto del servidor WebSocket (telemetría)

// --- 2. Parámetros del Radar ---
#define MAX_RANGE_CM      100          // Alcance máximo mostrado en el radar (cm)
#define ALERT_DISTANCE_CM 25.0f        // Distancia crítica para activar alerta roja (cm)
#define SWEEP_STEP_DEG    5            // Paso del servo en grados (ej. 5°)
#define SWEEP_MIN_DEG     0            // Ángulo mínimo de barrido
#define SWEEP_MAX_DEG     180          // Ángulo máximo de barrido
#define SWEEP_DELAY_MS    120          // Tiempo de espera entre pasos del servo (ms)

// --- 3. Modo de Simulación (sin sensores físicos) ---
// Cambia a `true` para probar la red WiFi y la interfaz web con datos virtuales
// sin necesidad de tener conectados el servo ni el HC-SR04.
#define SIMULATION_MODE   false

// --- 4. Comunicación Serial (diagnóstico) ---
#define SERIAL_BAUD       115200

// --- 5. Pines de hardware (referencia para tu circuito físico) ---
// Ajusta estos pines según el cableado de tu ESP32:
// #define PIN_SERVO      13
// #define PIN_TRIG       5
// #define PIN_ECHO       18
// #define PIN_LED_GREEN  19
// #define PIN_LED_RED    23
// #define PIN_BUZZER     4
// #define PIN_I2C_SDA    21
// #define PIN_I2C_SCL    22

#endif // RADAR_CONFIG_H
