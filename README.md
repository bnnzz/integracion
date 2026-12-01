# Radar Ultrasónico ESP32 — Módulo IoT en Tiempo Real

Interfaz web embebida y módulo de telemetría en tiempo real (HTTP + WebSocket) para el proyecto de **Radar Ultrasónico (0°–180°, HC-SR04 + Servo + LCD 16x2 I2C + LEDs + Zumbador)** funcionando completamente **sin acceso a internet** (ESP32 en modo Access Point).

---

## 1. Estructura del repositorio

```text
.
├── web/
│   └── index.html                  # Interfaz web completa (HTML5/CSS/JS puro, sin CDNs)
├── firmware/
│   └── radar_iot/
│       ├── config.h                # Único archivo a editar (WiFi, rango, alerta, simulación)
│       ├── web_interface.h         # index.html embebido en memoria Flash (PROGMEM)
│       ├── radar_iot.h             # Módulo IoT (AP WiFi + HTTP :80 + WebSocket :81)
│       └── radar_iot.ino           # Sketch de ejemplo listo para compilar e integrar
├── .gitignore
└── README.md
```

> **Nota:** También puedes abrir `web/index.html` directamente en tu navegador y activar el botón **Modo Demo / Simulador** para probar la interfaz sin ESP32.

---

## 2. Requisitos previos

### Hardware obligatorio
- **Placa ESP32** (ESP32 DevKit v1, WROOM-32, etc.).
  > **Importante:** **Arduino UNO / Nano NO son compatibles** con este módulo porque no cuentan con WiFi nativo ni memoria Flash/RAM suficiente para levantar un Access Point con servidor HTTP y WebSocket.

### Software y librerías en Arduino IDE
1. **Soporte para placas ESP32 (Gestor de Tarjetas):**
   - Nombre: **`esp32`** — Autor: **Espressif Systems**.
   - Incluye de serie `WiFi.h` y `WebServer.h`.
2. **Librería WebSocket (Gestor de Librerías):**
   - Nombre exacto: **`WebSockets`** — Autor: **Markus Sattler** (`links2004/arduinoWebSockets`).
   - *Asegúrate de instalar la de Markus Sattler (la que provee `<WebSocketsServer.h>`), no otras con nombres parecidos.*
3. *(Solo para el circuito físico de la Parte 1, si aún no las tienes instaladas)*:
   - **`ESP32Servo`** (Kevin Harrington / John K. Bennett) para el servo en ESP32.
   - **`LiquidCrystal I2C`** (Frank de Brabander) para la pantalla LCD 16x2 I2C.

---

## 3. Prueba rápida sin circuito (`SIMULATION_MODE true`)

Antes de conectar cables o sensores, puedes validar que el ESP32 crea la red WiFi y transmite datos en tiempo real:

1. Abre `firmware/radar_iot/radar_iot.ino` en **Arduino IDE** (los archivos `.h` se abrirán automáticamente como pestañas).
2. Ve a la pestaña **`config.h`** y activa el modo simulación:
   ```cpp
   #define SIMULATION_MODE true
   ```
3. Selecciona tu placa ESP32 y el puerto COM correspondiente, y sube el sketch.
4. Abre el **Monitor Serial** a `115200 baudios` y verifica que aparezca la IP asignada (por defecto `192.168.4.1`).
5. Desde tu PC o celular, conéctate a la red WiFi:
   - **SSID:** `Mi_Radar_ESP32`
   - **Contraseña:** `12345678`
6. Abre tu navegador y entra a:
   - **`http://192.168.4.1`**
7. Verás el indicador en **`Conectado`** y el radar barriendo de `0°` a `180°` con objetos virtuales, alertas en rojo y lecturas `SIN ECO`.

---

## 4. Guía de integración en 4 pasos (con tu código de la Parte 1)

### Paso 1: Configurar `config.h`
Abre `firmware/radar_iot/config.h` y ajusta tus parámetros:
- `AP_SSID` y `AP_PASSWORD` (mínimo 8 caracteres para WPA2).
- `MAX_RANGE_CM` (ej. `100`), `ALERT_DISTANCE_CM` (ej. `25.0f`) y `SWEEP_STEP_DEG` (`5`).
- Cambia `#define SIMULATION_MODE false` para usar tus sensores reales.

### Paso 2: Copiar los módulos a la carpeta de tu `.ino`
Copia estos **3 archivos** dentro de la misma carpeta donde tienes tu archivo `.ino` principal:
- `config.h`
- `web_interface.h`
- `radar_iot.h`

Al reabrir tu `.ino` en Arduino IDE, aparecerán automáticamente como pestañas y podrás incluirlos al inicio de tu sketch:
```cpp
#include "config.h"
#include "radar_iot.h"
```

### Paso 3: Agregar las 3 llamadas y reemplazar `delay()` por `radarDelay()`
1. **En `setup()`:** inicializa el módulo IoT una sola vez:
   ```cpp
   Serial.begin(SERIAL_BAUD);
   initRadarIoT();
   ```
2. **En `loop()`:** mantén vivo el servidor HTTP/WebSocket:
   ```cpp
   handleRadarIoT();
   ```
3. **Después de cada lectura del HC-SR04:** envía la telemetría al navegador:
   ```cpp
   sendRadarData(anguloActual, distanciaCm, sinEco, enAlerta, anguloMasCercano, distMasCercana);
   ```
   *(Opcional)* Si quieres que el botón **Reiniciar registro** de la web también reinicie tus variables en el ESP32:
   ```cpp
   if (consumeRadarResetRequest()) {
     anguloMasCercano = -1;
     distMasCercana   = -1.0f;
   }
   ```
4. **Reemplaza TODOS los `delay(ms)` de tu barrido por `radarDelay(ms)`:**
   ```cpp
   // ANTES: delay(120);
   radarDelay(120); // Mantiene activos HTTP y WebSocket mientras el servo se mueve
   ```

### Paso 4: Verificar el contrato JSON y solución de problemas comunes

#### Contrato JSON enviado por el ESP32 (`ws://192.168.4.1:81/`)
```json
{
  "angle": 90,
  "distance": 45.2,
  "noEcho": false,
  "alert": false,
  "closestAngle": 45,
  "closestDist": 18.5,
  "maxRange": 100
}
```
- Cuando `noEcho` es `true`, `distance` se serializa como `null` y la interfaz muestra **`SIN ECO`**.
- Cuando aún no hay objeto registrado, pasa `closestAngle = -1` y `closestDist = -1.0f` (se serializan como `null`).

#### Solución de problemas comunes

| Problema | Causa probable | Solución |
| :--- | :--- | :--- |
| **El ESP32 se reinicia (Brownout detector) al activar WiFi o mover el servo** | El WiFi del ESP32 genera picos de corriente (~300–400 mA) que, sumados al pico de arranque del servo, tumban el voltaje de 5V del USB. | **Alimenta el servo (y preferiblemente el HC-SR04/LCD) con una fuente externa de 5V (≥ 1–2A)** y **une las tierras (`GND`)** entre la fuente externa y el ESP32. Agrega un capacitor de `470 µF – 1000 µF` en la línea de 5V del servo si persiste. |
| **Carga la página `http://192.168.4.1` pero se queda en `Reconectando...`** | Puerto `81` bloqueado por firewall/antivirus, o el código usa `delay()` largos en vez de `radarDelay()`. | Reemplaza todos los `delay()` por `radarDelay()`, verifica que `WS_PORT` sea `81` en `config.h`, y desactiva temporalmente firewall/VPN en el dispositivo cliente (en celular, desactiva **Datos Móviles** si el teléfono intenta enrutar tráfico fuera del AP sin internet). |
| **El navegador abre HTTPS automáticamente y falla** | Algunos navegadores fuerzan `https://192.168.4.1`. | Escribe explícitamente **`http://192.168.4.1`** en la barra de direcciones. |
| **Error de compilación: `WebSocketsServer.h: No such file or directory`** | Falta la librería o se instaló una diferente. | Instala **`WebSockets` by Markus Sattler** desde el Gestor de Librerías de Arduino IDE. |
| **Los datos llegan lentos o el radar da saltos** | El bucle principal bloquea demasiado tiempo (por ejemplo, `pulseIn()` sin timeout). | Configura un *timeout* en `pulseIn(PIN_ECHO, HIGH, 25000)` (~25 ms equivale a ~4 m) para que un `SIN ECO` no congele el ESP32 durante 1 segundo completo. |
