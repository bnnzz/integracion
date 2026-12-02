# Radar Ultrasónico IoT — Arduino UNO + Puente Serial-a-WebSocket

Interfaz web en tiempo real (HTML5 `<canvas>` + WebSocket) para el proyecto de **Radar Ultrasónico (0°–180°, Servo + HC-SR04 + LCD 16x2 I2C + LEDs + Zumbador)** sobre un **Arduino UNO clásico** (sin WiFi integrado), utilizando un puente ligero en Node.js que lee el puerto USB y retransmite la telemetría por WebSocket a cualquier PC o celular en la red local.

---

## Estructura del repositorio

```text
.
├── firmware/
│   └── radar_uno/
│       ├── radar_serial.h      # Módulo ultra-ligero para Arduino UNO (2 funciones, cero String/JSON libs)
│       └── radar_uno.ino       # Sketch de ejemplo con modo simulación y puntos de integración
├── server/
│   ├── package.json            # Dependencias mínimas (express, ws, serialport, dotenv)
│   ├── .env.example            # Plantilla de configuración (puerto COM, baudios, simulación)
│   └── server.js               # Puente Serial -> WebSocket + servidor HTTP en un solo puerto
├── web/
│   └── index.html              # Interfaz de radar + telemetría (HTML5/CSS/JS puro, sin frameworks)
├── .gitignore
└── README.md
```

---

## Requisitos previos

- **Arduino UNO** conectado por cable USB + **Arduino IDE**.
- **Node.js** (v18 o superior recomendado) instalado en la PC donde se conectará el Arduino.

> **Prueba rápida sin Arduino:** Si solo quieres probar la interfaz web y el servidor WebSocket antes de conectar el circuito, instala las dependencias (`npm install` en `server/`), deja `SIMULATION_MODE=true` en `.env` y ejecuta `npm start`. También puedes abrir `web/index.html` directamente en tu navegador y pulsar **Simulador en Navegador**.

---

## Guía de integración paso a paso (para el circuito físico)

### Paso 1: Clonar el repositorio e instalar dependencias del servidor
```bash
git clone <URL_DE_TU_REPOSITORIO>
cd <CARPETA_DEL_REPOSITORIO>/server
npm install
```

### Paso 2: Configurar `server/.env` con tu puerto COM
1. Dentro de la carpeta `server/`, copia `.env.example` y renómbralo a **`.env`**:
   - En Windows (PowerShell): `Copy-Item .env.example .env`
   - En Linux/macOS: `cp .env.example .env`
2. Abre `server/.env` y configura:
   ```env
   SERIAL_PORT=COM3
   BAUD_RATE=115200
   PORT=3000
   SIMULATION_MODE=false
   ```
3. **¿Cómo saber cuál es tu puerto `COM`?**
   - Conecta tu Arduino UNO por USB.
   - Abre **Arduino IDE** → menú **Herramientas → Puerto** (por ejemplo `COM3`, `COM4` en Windows, o `/dev/ttyACM0` / `/dev/ttyUSB0` en Linux, `/dev/cu.usbmodem...` en macOS).
   - Escribe ese mismo puerto en `SERIAL_PORT` dentro de `server/.env`.

### Paso 3: Agregar 2 líneas a tu sketch `.ino` del Arduino UNO
1. Copia el archivo `firmware/radar_uno/radar_serial.h` dentro de la **misma carpeta** donde está tu archivo `.ino` actual.
2. Inclúyelo al inicio de tu sketch:
   ```cpp
   #include "radar_serial.h"
   ```
3. En `setup()`, inicializa la comunicación Serial (en lugar de `Serial.begin(...)`):
   ```cpp
   initRadarSerial(115200);
   ```
4. En tu ciclo de barrido (justo después de medir la distancia con el HC-SR04), llama a:
   ```cpp
   sendRadarData(anguloActual, distanciaCm, sinEco, enAlerta, anguloMasCercano, distMasCercana);
   ```
   - Si no hubo eco, pasa `sinEco = true` (la web mostrará **`SIN ECO`**).
   - Si todavía no tienes un objeto más cercano registrado, pasa `anguloMasCercano = -1` y `distMasCercana = -1.0`.
   - Sube el sketch actualizado a tu Arduino UNO.

> **Nota sobre RAM del Arduino UNO:** `radar_serial.h` no usa `String` dinámicos ni `ArduinoJson` y guarda todos los literales JSON en Flash (`F(...)`), por lo que es seguro para el límite de 2 KB de SRAM del Arduino UNO incluso usando `Servo.h` y `LiquidCrystal_I2C.h`.

### Paso 4: Cerrar el Monitor Serial, arrancar el servidor y abrir desde PC o celular
1. **Muy importante:** Cierra el **Monitor Serial** (y el Plotter Serial) de Arduino IDE para liberar el puerto `COM`.
2. Desde la carpeta `server/`, inicia el puente:
   ```bash
   npm start
   ```
3. La consola imprimirá automáticamente las direcciones listas para abrir:
   ```text
   URL Local   : http://localhost:3000
   URL Red LAN : http://192.168.X.X:3000
   ```
4. Abre **`http://localhost:3000`** en tu PC o **`http://192.168.X.X:3000`** desde cualquier celular conectado a la **misma red WiFi** o al **Hotspot móvil de tu laptop**.

---

## Contrato JSON (Arduino UNO → Puente Node.js → Navegador)

Cada línea enviada por USB termina en `\n` con este formato compacto:

```json
{"angle":90,"distance":45.2,"noEcho":false,"alert":false,"closestAngle":45,"closestDist":18.5,"maxRange":100}
```

---

## Solución de problemas comunes

| Problema | Causa probable | Solución |
| :--- | :--- | :--- |
| **`Access is denied` / `EACCES` / `EBUSY`** | El puerto COM está ocupado por otro programa. | Cierra el **Monitor Serial** de Arduino IDE y vuelve a ejecutar `npm start`. |
| **`File not found` / `ENOENT`** | El puerto escrito en `server/.env` no coincide con el Arduino. | Revisa la lista de puertos que imprime el servidor en consola y corrige `SERIAL_PORT` en `server/.env`. |
| **El celular no puede abrir `http://192.168.X.X:3000`** | Firewall de Windows bloqueando Node.js o dispositivos en redes distintas. | Verifica que PC y celular estén en el mismo WiFi/Hotspot y permite acceso en red privada para Node.js en el Firewall de Windows. |
| **El radar se queda congelado si no detecta nada** | `pulseIn()` sin límite de tiempo espera ~1 segundo por lectura. | Usa un timeout corto: `pulseIn(PIN_ECHO, HIGH, 25000UL)`. |
