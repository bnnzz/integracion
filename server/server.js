'use strict';

require('dotenv').config();

const http = require('http');
const os = require('os');
const path = require('path');
const express = require('express');
const { WebSocketServer, WebSocket } = require('ws');
const { SerialPort } = require('serialport');
const { ReadlineParser } = require('@serialport/parser-readline');

// ============================================================================
// 1. CONFIGURACIÓN (desde .env o valores por defecto)
// ============================================================================
const SERIAL_PORT = process.env.SERIAL_PORT || 'COM3';
const BAUD_RATE = Number(process.env.BAUD_RATE) || 115200;
const PORT = Number(process.env.PORT) || 3000;
const SIMULATION_MODE = String(process.env.SIMULATION_MODE || 'true').toLowerCase() === 'true';

const WEB_DIR = path.resolve(__dirname, '..', 'web');

// ============================================================================
// 2. SERVIDOR HTTP (Express) + WEBSOCKET EN EL MISMO PUERTO
// ============================================================================
const app = express();
app.use(express.static(WEB_DIR));

const server = http.createServer(app);
const wss = new WebSocketServer({ server });

let activeSerialPort = null;

function broadcastJSON(jsonString) {
  for (const client of wss.clients) {
    if (client.readyState === WebSocket.OPEN) {
      client.send(jsonString);
    }
  }
}

/**
 * Valida que una línea recibida sea un JSON válido que cumpla el contrato mínimo.
 * Devuelve el string JSON normalizado o null si no es válido.
 */
function validateTelemetryLine(line) {
  const trimmed = line.trim();
  if (!trimmed.startsWith('{') || !trimmed.endsWith('}')) {
    return null;
  }

  let data;
  try {
    data = JSON.parse(trimmed);
  } catch {
    return null;
  }

  if (!data || typeof data !== 'object') return null;
  if (typeof data.angle !== 'number' || !Number.isFinite(data.angle)) return null;

  return JSON.stringify(data);
}

// ============================================================================
// 3. MODO SIMULACIÓN EN SERVIDOR (sin Arduino conectado)
// ============================================================================
const simState = {
  angle: 0,
  direction: 1,
  stepDeg: 5,
  maxRange: 100,
  alertThreshold: 25,
  closestAngle: null,
  closestDist: null,
  tick: 0,
  targets: [
    { center: 35, halfWidth: 10, baseDist: 19.0, driftAmp: 3.0, driftFreq: 0.05 },
    { center: 95, halfWidth: 12, baseDist: 58.0, driftAmp: 5.5, driftFreq: 0.03 },
    { center: 145, halfWidth: 9, baseDist: 33.0, driftAmp: 13.0, driftFreq: 0.06 }
  ]
};

function startServerSimulation() {
  console.log('[SIM] SIMULATION_MODE=true -> Generando barrido virtual (0° <-> 180°) por WebSocket.');

  setInterval(() => {
    simState.tick += 1;
    const a = simState.angle;

    let detectedDist = null;
    for (let i = 0; i < simState.targets.length; i++) {
      const t = simState.targets[i];
      const delta = Math.abs(a - t.center);
      if (delta <= t.halfWidth) {
        const drift = Math.sin(simState.tick * t.driftFreq + i) * t.driftAmp;
        const jitter = (Math.random() - 0.5) * 0.8;
        const d = Math.max(5, Math.min(simState.maxRange - 2, t.baseDist + drift + delta * 0.35 + jitter));
        if (detectedDist === null || d < detectedDist) {
          detectedDist = d;
        }
      }
    }

    const noEcho = detectedDist === null || Math.random() < 0.04;
    const distance = noEcho ? null : Number(detectedDist.toFixed(1));
    const alert = !noEcho && distance <= simState.alertThreshold;

    if (!noEcho && (simState.closestDist === null || distance < simState.closestDist)) {
      simState.closestDist = distance;
      simState.closestAngle = a;
    }

    const packet = {
      angle: a,
      distance,
      noEcho,
      alert,
      closestAngle: simState.closestAngle,
      closestDist: simState.closestDist,
      maxRange: simState.maxRange
    };

    broadcastJSON(JSON.stringify(packet));

    simState.angle += simState.direction * simState.stepDeg;
    if (simState.angle >= 180) {
      simState.angle = 180;
      simState.direction = -1;
    } else if (simState.angle <= 0) {
      simState.angle = 0;
      simState.direction = 1;
    }
  }, 100);
}

// ============================================================================
// 4. MODO SERIAL REAL (Lectura USB desde Arduino UNO)
// ============================================================================
let serialRetryTimer = null;

async function printAvailablePorts() {
  try {
    const ports = await SerialPort.list();
    if (ports.length === 0) {
      console.log('[SERIAL] No se detectaron puertos seriales conectados.');
      return;
    }
    console.log('[SERIAL] Puertos detectados en esta PC:');
    for (const p of ports) {
      const desc = [p.manufacturer, p.friendlyName].filter(Boolean).join(' - ');
      console.log(`         • ${p.path}${desc ? ` (${desc})` : ''}`);
    }
  } catch {
    // Ignorar si el SO no permite enumerar puertos
  }
}

function scheduleSerialReconnect(delayMs = 4000) {
  if (serialRetryTimer) return;
  console.log(`[SERIAL] Reintentando conexión a ${SERIAL_PORT} en ${delayMs / 1000}s...`);
  serialRetryTimer = setTimeout(() => {
    serialRetryTimer = null;
    connectSerialPort();
  }, delayMs);
}

function connectSerialPort() {
  console.log(`[SERIAL] Abriendo puerto ${SERIAL_PORT} a ${BAUD_RATE} baudios...`);

  const port = new SerialPort({
    path: SERIAL_PORT,
    baudRate: BAUD_RATE,
    autoOpen: false
  });

  const parser = port.pipe(new ReadlineParser({ delimiter: '\n' }));

  port.on('open', () => {
    activeSerialPort = port;
    console.log(`[SERIAL] Conectado correctamente a ${SERIAL_PORT} (${BAUD_RATE} baud).`);
  });

  parser.on('data', (line) => {
    const validJson = validateTelemetryLine(line);
    if (validJson) {
      broadcastJSON(validJson);
    }
  });

  port.on('error', async (err) => {
    const msg = err && err.message ? err.message : String(err);
    console.error(`[SERIAL][ERROR] ${msg}`);

    if (/access is denied|eacces|ebusy|resource busy|cannot lock/i.test(msg)) {
      console.error('  ↳ El puerto está ocupado por otro programa.');
      console.error('  ↳ SOLUCIÓN: Cierra el Monitor Serial (o Plotter Serial) de Arduino IDE e intenta de nuevo.');
    } else if (/file not found|enoent|cannot open/i.test(msg)) {
      console.error(`  ↳ No se encontró el puerto "${SERIAL_PORT}". Verifica el cable USB y tu archivo server/.env.`);
      await printAvailablePorts();
    }

    activeSerialPort = null;
    scheduleSerialReconnect();
  });

  port.on('close', () => {
    if (activeSerialPort === port) {
      activeSerialPort = null;
      console.warn(`[SERIAL] Conexión cerrada en ${SERIAL_PORT}.`);
      scheduleSerialReconnect();
    }
  });

  port.open((err) => {
    if (err) {
      // El listener 'error' ya maneja el mensaje y el reintento si se emite;
      // si no se emitió automáticamente, lo invocamos explícitamente.
      port.emit('error', err);
    }
  });
}

// ============================================================================
// 5. EVENTOS WEBSOCKET (Clientes PC y Celulares)
// ============================================================================
wss.on('connection', (ws, req) => {
  const clientIp = req.socket.remoteAddress || 'desconocida';
  console.log(`[WS] Navegador conectado (${clientIp}) | Total clientes: ${wss.clients.size}`);

  ws.on('message', (raw) => {
    try {
      const msg = JSON.parse(raw.toString());
      if (msg && msg.cmd === 'resetClosest') {
        if (SIMULATION_MODE) {
          simState.closestAngle = null;
          simState.closestDist = null;
          console.log('[WS] Registro de objeto más cercano reiniciado (simulador).');
        } else if (activeSerialPort && activeSerialPort.isOpen) {
          activeSerialPort.write('R\n');
          console.log('[WS] Comando de reinicio enviado al Arduino UNO ("R").');
        }
      }
    } catch {
      // Ignorar tramas no válidas del cliente
    }
  });

  ws.on('close', () => {
    console.log(`[WS] Navegador desconectado | Total clientes: ${wss.clients.size}`);
  });
});

// ============================================================================
// 6. DETECCIÓN DE IP LOCAL Y ARRANQUE DEL SERVIDOR
// ============================================================================
function getLocalIPv4Addresses() {
  const interfaces = os.networkInterfaces();
  const addresses = [];
  for (const name of Object.keys(interfaces)) {
    for (const iface of interfaces[name] || []) {
      if (iface.family === 'IPv4' && !iface.internal) {
        addresses.push({ name, address: iface.address });
      }
    }
  }
  return addresses;
}

server.listen(PORT, '0.0.0.0', () => {
  const lanIps = getLocalIPv4Addresses();

  console.log('\n==============================================================');
  console.log('   RADAR ULTRASÓNICO — PUENTE SERIAL-A-WEBSOCKET (ARDUINO UNO)');
  console.log('==============================================================');
  console.log(`Modo activo : ${SIMULATION_MODE ? 'SIMULACIÓN (sin Arduino)' : `SERIAL REAL (${SERIAL_PORT} @ ${BAUD_RATE})`}`);
  console.log(`URL Local   : http://localhost:${PORT}`);
  if (lanIps.length > 0) {
    for (const item of lanIps) {
      console.log(`URL Red LAN : http://${item.address}:${PORT}  (${item.name})`);
    }
  } else {
    console.log('URL Red LAN : (Sin interfaz WiFi/LAN activa detectada)');
  }
  console.log('--------------------------------------------------------------');
  console.log('Abre la URL Red LAN desde cualquier celular conectado al mismo');
  console.log('WiFi o al Hotspot de esta PC.');
  console.log('==============================================================\n');

  if (SIMULATION_MODE) {
    startServerSimulation();
  } else {
    connectSerialPort();
  }
});
