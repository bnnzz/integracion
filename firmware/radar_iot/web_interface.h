#ifndef WEB_INTERFACE_H
#define WEB_INTERFACE_H

#include <pgmspace.h>

// Interfaz web embebida en memoria Flash (generada desde web/index.html)
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="es">
<head>
  <meta charset="UTF-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no" />
  <title>ESP32 Radar Ultrasónico — Telemetría IoT</title>
  <style>
    :root {
      --bg-base: #070c0e;
      --bg-panel: #0d1519;
      --bg-card: #111d22;
      --border-subtle: #1c2f36;
      --text-primary: #e6f2f0;
      --text-muted: #7f9ba3;
      --green: #00e676;
      --green-dim: rgba(0, 230, 118, 0.16);
      --green-glow: rgba(0, 230, 118, 0.45);
      --red: #ff3b4e;
      --red-dim: rgba(255, 59, 78, 0.18);
      --red-glow: rgba(255, 59, 78, 0.5);
      --amber: #ffb300;
      --amber-dim: rgba(255, 179, 0, 0.16);
      --cyan: #29b6f6;
      --cyan-dim: rgba(41, 182, 246, 0.16);
      --font-sans: system-ui, -apple-system, "Segoe UI", Roboto, sans-serif;
      --font-mono: ui-monospace, "Cascadia Mono", "Consolas", "Courier New", monospace;
    }

    * {
      box-sizing: border-box;
      margin: 0;
      padding: 0;
    }

    body {
      background-color: var(--bg-base);
      background-image:
        radial-gradient(circle at 20% 0%, rgba(0, 230, 118, 0.06), transparent 45%),
        radial-gradient(circle at 80% 100%, rgba(41, 182, 246, 0.05), transparent 45%);
      color: var(--text-primary);
      font-family: var(--font-sans);
      min-height: 100vh;
      display: flex;
      flex-direction: column;
      line-height: 1.4;
      -webkit-font-smoothing: antialiased;
    }

    /* Header */
    .topbar {
      display: flex;
      flex-wrap: wrap;
      align-items: center;
      justify-content: space-between;
      gap: 0.75rem;
      padding: 0.85rem 1.25rem;
      background: var(--bg-panel);
      border-bottom: 1px solid var(--border-subtle);
    }

    .brand {
      display: flex;
      align-items: center;
      gap: 0.7rem;
    }

    .brand-icon {
      width: 34px;
      height: 34px;
      border-radius: 8px;
      background: var(--green-dim);
      border: 1px solid rgba(0, 230, 118, 0.35);
      display: grid;
      place-items: center;
      flex-shrink: 0;
    }

    .brand-icon svg {
      width: 20px;
      height: 20px;
      stroke: var(--green);
      fill: none;
      stroke-width: 2;
    }

    .brand-title {
      font-size: 1.05rem;
      font-weight: 700;
      letter-spacing: 0.02em;
    }

    .brand-sub {
      font-size: 0.75rem;
      color: var(--text-muted);
      font-family: var(--font-mono);
    }

    .topbar-actions {
      display: flex;
      align-items: center;
      flex-wrap: wrap;
      gap: 0.65rem;
    }

    /* Connection badge */
    .conn-badge {
      display: inline-flex;
      align-items: center;
      gap: 0.45rem;
      padding: 0.4rem 0.75rem;
      border-radius: 999px;
      font-size: 0.8rem;
      font-weight: 600;
      font-family: var(--font-mono);
      border: 1px solid var(--border-subtle);
      background: var(--bg-card);
      transition: all 0.25s ease;
    }

    .conn-dot {
      width: 9px;
      height: 9px;
      border-radius: 50%;
      background: var(--amber);
      box-shadow: 0 0 8px var(--amber);
    }

    .conn-badge.connected {
      color: var(--green);
      border-color: rgba(0, 230, 118, 0.4);
      background: var(--green-dim);
    }
    .conn-badge.connected .conn-dot {
      background: var(--green);
      box-shadow: 0 0 8px var(--green);
    }

    .conn-badge.reconnecting {
      color: var(--amber);
      border-color: rgba(255, 179, 0, 0.4);
      background: var(--amber-dim);
    }
    .conn-badge.reconnecting .conn-dot {
      background: var(--amber);
      box-shadow: 0 0 8px var(--amber);
      animation: pulse 1.2s infinite;
    }

    .conn-badge.simulation {
      color: var(--cyan);
      border-color: rgba(41, 182, 246, 0.45);
      background: var(--cyan-dim);
    }
    .conn-badge.simulation .conn-dot {
      background: var(--cyan);
      box-shadow: 0 0 8px var(--cyan);
      animation: pulse 1.8s infinite;
    }

    @keyframes pulse {
      0%, 100% { opacity: 1; transform: scale(1); }
      50% { opacity: 0.4; transform: scale(0.85); }
    }

    /* Buttons */
    .btn {
      appearance: none;
      border: 1px solid var(--border-subtle);
      background: var(--bg-card);
      color: var(--text-primary);
      font-family: var(--font-sans);
      font-size: 0.82rem;
      font-weight: 600;
      padding: 0.48rem 0.9rem;
      border-radius: 8px;
      cursor: pointer;
      display: inline-flex;
      align-items: center;
      justify-content: center;
      gap: 0.45rem;
      transition: background 0.2s, border-color 0.2s, transform 0.1s, box-shadow 0.2s;
    }

    .btn:hover {
      background: #17272e;
      border-color: #2d4b57;
    }

    .btn:active {
      transform: scale(0.98);
    }

    .btn-demo.active {
      background: var(--cyan-dim);
      border-color: var(--cyan);
      color: #81d4fa;
      box-shadow: 0 0 14px rgba(41, 182, 246, 0.25);
    }

    .btn-reset {
      padding: 0.35rem 0.7rem;
      font-size: 0.75rem;
    }

    /* Main Grid */
    .workspace {
      flex: 1;
      display: grid;
      grid-template-columns: minmax(0, 1.65fr) minmax(300px, 1fr);
      gap: 1rem;
      padding: 1rem 1.25rem 1.25rem;
      max-width: 1440px;
      width: 100%;
      margin: 0 auto;
    }

    /* Radar Stage */
    .radar-panel {
      background: var(--bg-panel);
      border: 1px solid var(--border-subtle);
      border-radius: 14px;
      padding: 1rem;
      display: flex;
      flex-direction: column;
      gap: 0.75rem;
      transition: border-color 0.25s ease, box-shadow 0.25s ease;
    }

    .radar-panel.alert-active {
      border-color: rgba(255, 59, 78, 0.55);
      box-shadow: inset 0 0 28px rgba(255, 59, 78, 0.08);
    }

    .panel-header {
      display: flex;
      align-items: center;
      justify-content: space-between;
      flex-wrap: wrap;
      gap: 0.5rem;
    }

    .panel-title {
      font-size: 0.82rem;
      text-transform: uppercase;
      letter-spacing: 0.09em;
      color: var(--text-muted);
      font-weight: 700;
    }

    .radar-meta {
      display: flex;
      align-items: center;
      gap: 0.9rem;
      font-family: var(--font-mono);
      font-size: 0.75rem;
      color: var(--text-muted);
    }

    .canvas-wrap {
      position: relative;
      width: 100%;
      aspect-ratio: 16 / 9.6;
      min-height: 260px;
      background: radial-gradient(circle at 50% 94%, #091812 0%, #050b0d 72%);
      border-radius: 10px;
      border: 1px solid #16282e;
      overflow: hidden;
    }

    canvas#radarCanvas {
      display: block;
      width: 100%;
      height: 100%;
    }

    .radar-legend {
      display: flex;
      flex-wrap: wrap;
      align-items: center;
      justify-content: space-between;
      gap: 0.65rem;
      font-size: 0.76rem;
      color: var(--text-muted);
      padding-top: 0.2rem;
    }

    .legend-items {
      display: flex;
      flex-wrap: wrap;
      gap: 1rem;
    }

    .legend-item {
      display: inline-flex;
      align-items: center;
      gap: 0.4rem;
    }

    .swatch {
      width: 10px;
      height: 10px;
      border-radius: 50%;
    }
    .swatch.green { background: var(--green); box-shadow: 0 0 6px var(--green); }
    .swatch.red { background: var(--red); box-shadow: 0 0 6px var(--red); }

    /* Telemetry Panel (Enhanced LCD 16x2) */
    .telemetry-panel {
      display: flex;
      flex-direction: column;
      gap: 0.85rem;
    }

    .card {
      background: var(--bg-panel);
      border: 1px solid var(--border-subtle);
      border-radius: 14px;
      padding: 0.95rem 1.05rem;
    }

    /* Zone Status + Simulated Physical LEDs */
    .zone-card {
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 0.75rem;
      transition: background 0.25s, border-color 0.25s;
    }

    .zone-card.safe {
      border-color: rgba(0, 230, 118, 0.4);
      background: linear-gradient(135deg, rgba(0, 230, 118, 0.1), var(--bg-panel) 65%);
    }

    .zone-card.alert {
      border-color: rgba(255, 59, 78, 0.6);
      background: linear-gradient(135deg, rgba(255, 59, 78, 0.16), var(--bg-panel) 65%);
    }

    .zone-label {
      font-size: 0.72rem;
      text-transform: uppercase;
      letter-spacing: 0.08em;
      color: var(--text-muted);
      margin-bottom: 0.2rem;
    }

    .zone-value {
      font-size: 1.25rem;
      font-weight: 800;
      letter-spacing: 0.04em;
      font-family: var(--font-mono);
    }

    .zone-card.safe .zone-value { color: var(--green); }
    .zone-card.alert .zone-value { color: var(--red); }

    .led-bank {
      display: flex;
      align-items: center;
      gap: 0.7rem;
      background: #080e11;
      padding: 0.45rem 0.65rem;
      border-radius: 10px;
      border: 1px solid var(--border-subtle);
    }

    .led-unit {
      display: flex;
      flex-direction: column;
      align-items: center;
      gap: 0.22rem;
      font-size: 0.62rem;
      font-family: var(--font-mono);
      color: var(--text-muted);
    }

    .led-bulb {
      width: 14px;
      height: 14px;
      border-radius: 50%;
      background: #1b282e;
      border: 1px solid #2b3f47;
      transition: all 0.2s ease;
    }

    .led-bulb.green.on {
      background: var(--green);
      border-color: #b9f6ca;
      box-shadow: 0 0 12px var(--green), 0 0 22px var(--green-glow);
    }

    .led-bulb.red.on {
      background: var(--red);
      border-color: #ffcdd2;
      box-shadow: 0 0 12px var(--red), 0 0 22px var(--red-glow);
    }

    /* Primary Metrics (Angle & Distance) */
    .metrics-grid {
      display: grid;
      grid-template-columns: 1fr 1fr;
      gap: 0.85rem;
    }

    .metric-box {
      background: var(--bg-panel);
      border: 1px solid var(--border-subtle);
      border-radius: 14px;
      padding: 0.9rem 1rem;
      display: flex;
      flex-direction: column;
      gap: 0.3rem;
    }

    .metric-label {
      font-size: 0.72rem;
      text-transform: uppercase;
      letter-spacing: 0.08em;
      color: var(--text-muted);
    }

    .metric-value {
      font-family: var(--font-mono);
      font-size: 1.75rem;
      font-weight: 700;
      color: var(--text-primary);
      line-height: 1.15;
    }

    .metric-unit {
      font-size: 0.9rem;
      font-weight: 500;
      color: var(--text-muted);
      margin-left: 0.15rem;
    }

    .metric-value.no-echo {
      font-size: 1.35rem;
      color: var(--amber);
      letter-spacing: 0.05em;
    }

    .metric-value.alert-text {
      color: var(--red);
    }

    /* LCD 16x2 Mirror Strip */
    .lcd-screen {
      background: #0a1f16;
      border: 2px solid #1d3c2f;
      border-radius: 10px;
      padding: 0.65rem 0.85rem;
      font-family: var(--font-mono);
      font-size: 0.86rem;
      color: #69f0ae;
      text-shadow: 0 0 6px rgba(105, 240, 174, 0.35);
      letter-spacing: 0.08em;
      line-height: 1.5;
      box-shadow: inset 0 2px 10px rgba(0, 0, 0, 0.6);
      overflow-x: auto;
      white-space: pre;
    }

    /* Closest Object Card */
    .closest-header {
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 0.5rem;
      margin-bottom: 0.65rem;
    }

    .closest-grid {
      display: grid;
      grid-template-columns: 1fr 1fr;
      gap: 0.65rem;
    }

    .closest-item {
      background: var(--bg-card);
      border: 1px solid var(--border-subtle);
      border-radius: 9px;
      padding: 0.55rem 0.75rem;
    }

    .closest-item span {
      display: block;
      font-size: 0.68rem;
      color: var(--text-muted);
      text-transform: uppercase;
      letter-spacing: 0.06em;
    }

    .closest-item strong {
      font-family: var(--font-mono);
      font-size: 1.15rem;
      color: var(--text-primary);
    }

    /* Simulator Options & Telemetry Debug */
    .sim-controls {
      display: none;
      flex-direction: column;
      gap: 0.55rem;
      padding-top: 0.6rem;
      margin-top: 0.6rem;
      border-top: 1px dashed var(--border-subtle);
    }

    .sim-controls.visible {
      display: flex;
    }

    .sim-row {
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 0.5rem;
      font-size: 0.78rem;
      color: var(--text-muted);
    }

    .sim-row select {
      background: var(--bg-card);
      color: var(--text-primary);
      border: 1px solid var(--border-subtle);
      border-radius: 6px;
      padding: 0.25rem 0.5rem;
      font-family: var(--font-mono);
      font-size: 0.78rem;
    }

    .json-preview {
      margin-top: 0.45rem;
      background: #070d10;
      border: 1px solid var(--border-subtle);
      border-radius: 8px;
      padding: 0.55rem 0.7rem;
      font-family: var(--font-mono);
      font-size: 0.72rem;
      color: #8fb8c4;
      overflow-x: auto;
      white-space: nowrap;
    }

    /* Responsive */
    @media (max-width: 920px) {
      .workspace {
        grid-template-columns: 1fr;
        padding: 0.75rem;
      }

      .canvas-wrap {
        aspect-ratio: 16 / 10.5;
      }
    }

    @media (max-width: 480px) {
      .topbar {
        padding: 0.75rem;
      }

      .metric-value {
        font-size: 1.45rem;
      }

      .canvas-wrap {
        aspect-ratio: 4 / 3;
      }
    }
  </style>
</head>
<body>
  <header class="topbar">
    <div class="brand">
      <div class="brand-icon" aria-hidden="true">
        <svg viewBox="0 0 24 24">
          <path d="M12 18a6 6 0 1 0-6-6" />
          <path d="M12 18a10 10 0 1 0-10-10" />
          <line x1="12" y1="18" x2="18.5" y2="10.5" />
          <circle cx="12" cy="18" r="1.5" fill="currentColor" />
        </svg>
      </div>
      <div>
        <div class="brand-title">ESP32 Radar Ultrasónico</div>
        <div class="brand-sub">HC-SR04 + Servo 0°–180° · Modo Access Point</div>
      </div>
    </div>

    <div class="topbar-actions">
      <div id="connBadge" class="conn-badge reconnecting" role="status" aria-live="polite">
        <span class="conn-dot"></span>
        <span id="connText">Reconectando</span>
      </div>
      <button id="btnDemo" class="btn btn-demo" type="button">
        Modo Demo / Simulador
      </button>
    </div>
  </header>

  <main class="workspace">
    <!-- Radar Canvas Section -->
    <section id="radarPanel" class="radar-panel" aria-label="Visualización de radar">
      <div class="panel-header">
        <span class="panel-title">Barrido Ultrasónico (0° — 180°)</span>
        <div class="radar-meta">
          <span>Rango: <strong id="metaRange">100</strong> cm</span>
          <span>WS: <strong id="metaWsUrl">--</strong></span>
        </div>
      </div>

      <div class="canvas-wrap" id="canvasWrap">
        <canvas id="radarCanvas"></canvas>
      </div>

      <div class="radar-legend">
        <div class="legend-items">
          <span class="legend-item"><span class="swatch green"></span>Zona libre</span>
          <span class="legend-item"><span class="swatch red"></span>Alerta crítica</span>
        </div>
        <span id="frameRateHint">Estela y blips con persistencia activa</span>
      </div>
    </section>

    <!-- Telemetry & Controls Section -->
    <aside class="telemetry-panel" aria-label="Panel de telemetría">
      <!-- Zone Status & Simulated LEDs -->
      <div id="zoneCard" class="card zone-card safe">
        <div>
          <div class="zone-label">Estado de Zona</div>
          <div id="zoneValue" class="zone-value">ZONA LIBRE</div>
        </div>
        <div class="led-bank" aria-label="Indicadores LED simulados">
          <div class="led-unit">
            <span id="ledGreen" class="led-bulb green on"></span>
            <span>VERDE</span>
          </div>
          <div class="led-unit">
            <span id="ledRed" class="led-bulb red"></span>
            <span>ROJO</span>
          </div>
        </div>
      </div>

      <!-- Real-time Angle & Distance -->
      <div class="metrics-grid">
        <div class="metric-box">
          <span class="metric-label">Ángulo Actual</span>
          <div id="valAngle" class="metric-value">0<span class="metric-unit">°</span></div>
        </div>
        <div class="metric-box">
          <span class="metric-label">Distancia</span>
          <div id="valDistance" class="metric-value">--<span class="metric-unit">cm</span></div>
        </div>
      </div>

      <!-- Virtual LCD 16x2 Mirror -->
      <div class="card">
        <div class="panel-header" style="margin-bottom: 0.5rem;">
          <span class="panel-title">Espejo LCD 16x2</span>
        </div>
        <div id="lcdDisplay" class="lcd-screen">ANG:  0°  D:  --
ESTADO: LIBRE   </div>
      </div>

      <!-- Closest Object Record -->
      <div class="card">
        <div class="closest-header">
          <span class="panel-title">Objeto Más Cercano</span>
          <button id="btnResetClosest" class="btn btn-reset" type="button">
            Reiniciar registro
          </button>
        </div>
        <div class="closest-grid">
          <div class="closest-item">
            <span>Ángulo</span>
            <strong id="valClosestAngle">--°</strong>
          </div>
          <div class="closest-item">
            <span>Distancia</span>
            <strong id="valClosestDist">-- cm</strong>
          </div>
        </div>
      </div>

      <!-- Connection & Simulator Controls / JSON Contract Monitor -->
      <div class="card">
        <div class="panel-header">
          <span class="panel-title">Telemetría JSON (Contrato WS)</span>
        </div>
        <div id="jsonPreview" class="json-preview">Esperando tramas JSON...</div>

        <div id="simControls" class="sim-controls">
          <div class="sim-row">
            <label for="simStep">Paso del servo (simulador):</label>
            <select id="simStep">
              <option value="2">2°</option>
              <option value="5" selected>5° (estándar)</option>
              <option value="10">10°</option>
            </select>
          </div>
          <div class="sim-row">
            <label for="simThreshold">Distancia crítica (alerta):</label>
            <select id="simThreshold">
              <option value="20">20 cm</option>
              <option value="30" selected>30 cm</option>
              <option value="40">40 cm</option>
            </select>
          </div>
        </div>
      </div>
    </aside>
  </main>

  <script>
    /**
     * =========================================================================
     * CONTRATO JSON ESTRICTO (ESP32 -> Cliente Web vía WebSocket puerto 81)
     * =========================================================================
     * {
     *   "angle":        number,  // Ángulo actual del servo [0..180] en grados
     *   "distance":     number,  // Distancia medida en cm (>= 0)
     *   "noEcho":       boolean, // true si el HC-SR04 no recibió eco válido
     *   "alert":        boolean, // true si el objeto está dentro de la zona crítica
     *   "closestAngle": number,  // Ángulo del objeto más cercano en el barrido actual
     *   "closestDist":  number,  // Distancia (cm) del objeto más cercano (<= 0 o >= maxRange si no hay)
     *   "maxRange":     number   // Alcance máximo del radar en cm (ej. 100)
     * }
     *
     * Comando opcional Cliente -> ESP32:
     *   {"cmd": "resetClosest"}
     * =========================================================================
     */
    (() => {
      "use strict";

      // ---------- DOM References ----------
      const canvas = document.getElementById("radarCanvas");
      const canvasWrap = document.getElementById("canvasWrap");
      const ctx = canvas.getContext("2d");

      const radarPanel = document.getElementById("radarPanel");
      const connBadge = document.getElementById("connBadge");
      const connText = document.getElementById("connText");
      const metaRange = document.getElementById("metaRange");
      const metaWsUrl = document.getElementById("metaWsUrl");

      const zoneCard = document.getElementById("zoneCard");
      const zoneValue = document.getElementById("zoneValue");
      const ledGreen = document.getElementById("ledGreen");
      const ledRed = document.getElementById("ledRed");

      const valAngle = document.getElementById("valAngle");
      const valDistance = document.getElementById("valDistance");
      const lcdDisplay = document.getElementById("lcdDisplay");
      const valClosestAngle = document.getElementById("valClosestAngle");
      const valClosestDist = document.getElementById("valClosestDist");
      const jsonPreview = document.getElementById("jsonPreview");

      const btnDemo = document.getElementById("btnDemo");
      const btnResetClosest = document.getElementById("btnResetClosest");
      const simControls = document.getElementById("simControls");
      const simStepSelect = document.getElementById("simStep");
      const simThresholdSelect = document.getElementById("simThreshold");

      // ---------- Application State ----------
      const state = {
        // Latest radar reading
        targetAngle: 0,
        renderAngle: 0,
        sweepDir: 1, // 1 = 0->180, -1 = 180->0
        distance: 0,
        noEcho: true,
        alert: false,
        maxRange: 100,

        // Closest object tracking
        closestAngle: null,
        closestDist: null,
        localResetActive: false,

        // Visual persistence
        blips: [], // { angle, distance, alert, createdAt }
        trail: [], // { angle, alert, createdAt }
        blipLifetimeMs: 4200,
        trailLifetimeMs: 650,

        // Connection & mode
        mode: "ws", // "ws" | "sim"
        wsStatus: "reconnecting", // "connected" | "reconnecting" | "simulation"
        ws: null,
        reconnectTimer: null,
        reconnectDelayMs: 1500,

        // Simulator state
        simTimer: null,
        simAngle: 0,
        simDir: 1,
        simStep: 5,
        simThreshold: 30,
        simClosestAngle: null,
        simClosestDist: null
      };

      // ---------- WebSocket Endpoint ----------
      const wsHost = window.location.hostname || "192.168.4.1";
      const wsUrl = `ws://${wsHost}:81/`;
      metaWsUrl.textContent = wsUrl;

      // ---------- Strict JSON Validation & Ingestion ----------
      function parseTelemetryPacket(raw) {
        let data;
        try {
          data = typeof raw === "string" ? JSON.parse(raw) : raw;
        } catch {
          return null;
        }
        if (!data || typeof data !== "object") return null;

        const angle = Number(data.angle);
        const distance = Number(data.distance);
        const maxRange = Number(data.maxRange);
        const closestAngle = Number(data.closestAngle);
        const closestDist = Number(data.closestDist);

        if (!Number.isFinite(angle)) return null;

        return {
          angle: Math.max(0, Math.min(180, angle)),
          distance: Number.isFinite(distance) && distance >= 0 ? distance : 0,
          noEcho: Boolean(data.noEcho),
          alert: Boolean(data.alert),
          closestAngle: Number.isFinite(closestAngle) ? Math.max(0, Math.min(180, closestAngle)) : null,
          closestDist: Number.isFinite(closestDist) && closestDist > 0 ? closestDist : null,
          maxRange: Number.isFinite(maxRange) && maxRange > 0 ? maxRange : state.maxRange
        };
      }

      function applyTelemetry(packet) {
        const now = performance.now();

        // Detect sweep direction from incoming angle delta
        const delta = packet.angle - state.targetAngle;
        if (Math.abs(delta) > 0.1) {
          state.sweepDir = delta > 0 ? 1 : -1;
        }

        state.targetAngle = packet.angle;
        state.distance = packet.distance;
        state.noEcho = packet.noEcho;
        state.alert = packet.alert;
        state.maxRange = packet.maxRange;

        // Add phosphor trail sample
        state.trail.push({
          angle: packet.angle,
          alert: packet.alert,
          createdAt: now
        });

        // Register blip when valid echo is within radar range
        if (!packet.noEcho && packet.distance > 0 && packet.distance <= packet.maxRange) {
          state.blips.push({
            angle: packet.angle,
            distance: packet.distance,
            alert: packet.alert,
            createdAt: now
          });
        }

        // Update closest object record
        if (state.localResetActive) {
          // After manual reset, track locally from fresh readings
          if (!packet.noEcho && packet.distance > 0 && packet.distance <= packet.maxRange) {
            if (state.closestDist === null || packet.distance < state.closestDist) {
              state.closestDist = packet.distance;
              state.closestAngle = packet.angle;
            }
          }
        } else if (packet.closestDist !== null && packet.closestDist <= packet.maxRange) {
          state.closestDist = packet.closestDist;
          state.closestAngle = packet.closestAngle;
        } else if (!packet.noEcho && packet.distance > 0 && packet.distance <= packet.maxRange) {
          if (state.closestDist === null || packet.distance < state.closestDist) {
            state.closestDist = packet.distance;
            state.closestAngle = packet.angle;
          }
        }

        updateTelemetryUI(packet);
      }

      // ---------- UI Updates ----------
      function setConnectionBadge(status) {
        state.wsStatus = status;
        connBadge.classList.remove("connected", "reconnecting", "simulation");
        if (status === "connected") {
          connBadge.classList.add("connected");
          connText.textContent = "Conectado";
        } else if (status === "simulation") {
          connBadge.classList.add("simulation");
          connText.textContent = "Simulación";
        } else {
          connBadge.classList.add("reconnecting");
          connText.textContent = "Reconectando";
        }
      }

      function updateTelemetryUI(packet) {
        metaRange.textContent = Math.round(state.maxRange);

        // Angle
        const angleStr = Math.round(packet.angle).toString();
        valAngle.innerHTML = `${angleStr}<span class="metric-unit">°</span>`;

        // Distance or SIN ECO
        if (packet.noEcho) {
          valDistance.className = "metric-value no-echo";
          valDistance.textContent = "SIN ECO";
        } else {
          valDistance.className = packet.alert ? "metric-value alert-text" : "metric-value";
          valDistance.innerHTML = `${packet.distance.toFixed(1)}<span class="metric-unit">cm</span>`;
        }

        // Zone status & LEDs
        if (packet.alert) {
          zoneCard.classList.remove("safe");
          zoneCard.classList.add("alert");
          radarPanel.classList.add("alert-active");
          zoneValue.textContent = "ALERTA";
          ledRed.classList.add("on");
          ledGreen.classList.remove("on");
        } else {
          zoneCard.classList.remove("alert");
          zoneCard.classList.add("safe");
          radarPanel.classList.remove("alert-active");
          zoneValue.textContent = "ZONA LIBRE";
          ledGreen.classList.add("on");
          ledRed.classList.remove("on");
        }

        // Closest object
        if (state.closestDist !== null && state.closestAngle !== null) {
          valClosestAngle.textContent = `${Math.round(state.closestAngle)}°`;
          valClosestDist.textContent = `${state.closestDist.toFixed(1)} cm`;
        } else {
          valClosestAngle.textContent = "--°";
          valClosestDist.textContent = "-- cm";
        }

        // LCD 16x2 Mirror
        const lcdAngle = angleStr.padStart(3, " ");
        const lcdDist = packet.noEcho
          ? "SIN ECO"
          : `${packet.distance.toFixed(1).padStart(5, " ")}cm`;
        const line1 = `A:${lcdAngle}° D:${lcdDist}`.slice(0, 16).padEnd(16, " ");
        const line2 = (packet.alert ? "!! ALERTA !!" : "ZONA LIBRE").padEnd(16, " ");
        lcdDisplay.textContent = `${line1}\n${line2}`;

        // Raw JSON monitor
        const displayObj = {
          angle: Number(packet.angle.toFixed(1)),
          distance: Number(packet.distance.toFixed(1)),
          noEcho: packet.noEcho,
          alert: packet.alert,
          closestAngle: state.closestAngle !== null ? Number(state.closestAngle.toFixed(1)) : 0,
          closestDist: state.closestDist !== null ? Number(state.closestDist.toFixed(1)) : 0,
          maxRange: Math.round(state.maxRange)
        };
        jsonPreview.textContent = JSON.stringify(displayObj);
      }

      // ---------- WebSocket Manager ----------
      function clearReconnectTimer() {
        if (state.reconnectTimer !== null) {
          clearTimeout(state.reconnectTimer);
          state.reconnectTimer = null;
        }
      }

      function disconnectWebSocket() {
        clearReconnectTimer();
        if (state.ws) {
          state.ws.onopen = null;
          state.ws.onmessage = null;
          state.ws.onerror = null;
          state.ws.onclose = null;
          try {
            state.ws.close();
          } catch {
            // Ignore close errors
          }
          state.ws = null;
        }
      }

      function connectWebSocket() {
        if (state.mode !== "ws") return;
        disconnectWebSocket();
        setConnectionBadge("reconnecting");

        try {
          const ws = new WebSocket(wsUrl);
          state.ws = ws;

          ws.onopen = () => {
            if (state.mode !== "ws") {
              ws.close();
              return;
            }
            setConnectionBadge("connected");
          };

          ws.onmessage = (event) => {
            if (state.mode !== "ws") return;
            const packet = parseTelemetryPacket(event.data);
            if (packet) {
              applyTelemetry(packet);
            }
          };

          ws.onerror = () => {
            // onclose will handle scheduling reconnect
          };

          ws.onclose = () => {
            if (state.mode !== "ws") return;
            setConnectionBadge("reconnecting");
            scheduleReconnect();
          };
        } catch {
          setConnectionBadge("reconnecting");
          scheduleReconnect();
        }
      }

      function scheduleReconnect() {
        clearReconnectTimer();
        if (state.mode !== "ws") return;
        state.reconnectTimer = setTimeout(() => {
          connectWebSocket();
        }, state.reconnectDelayMs);
      }

      // ---------- Built-in Simulator (Demo Mode) ----------
      // Simulated objects in the 0°..180° field of view
      const SIM_OBJECTS = [
        { angleCenter: 35, halfWidth: 9, baseDist: 22 },  // Critical zone (red alert)
        { angleCenter: 88, halfWidth: 11, baseDist: 58 }, // Safe zone (green)
        { angleCenter: 138, halfWidth: 8, baseDist: 76 }, // Safe zone (green)
        { angleCenter: 162, halfWidth: 6, baseDist: 17 }  // Critical zone (red alert)
      ];

      function stepSimulator() {
        const maxRange = 100;
        const threshold = state.simThreshold;
        const angle = state.simAngle;

        // Evaluate simulated environment at current angle
        let detectedDist = null;
        for (const obj of SIM_OBJECTS) {
          const offset = Math.abs(angle - obj.angleCenter);
          if (offset <= obj.halfWidth) {
            // Slight realistic HC-SR04 jitter (+/- 1.2 cm) + curvature
            const jitter = (Math.random() - 0.5) * 2.4;
            const candidate = Math.max(4, obj.baseDist + offset * 0.45 + jitter);
            if (detectedDist === null || candidate < detectedDist) {
              detectedDist = candidate;
            }
          }
        }

        // Occasional random "noEcho" or empty space
        let noEcho = false;
        let distance = 0;
        if (detectedDist === null) {
          // Empty sector: 75% SIN ECO, 25% distant background wall (88..98 cm)
          if (Math.random() < 0.75) {
            noEcho = true;
            distance = 0;
          } else {
            noEcho = false;
            distance = 88 + Math.random() * 10;
          }
        } else {
          // 6% chance of missed echo even on a target (realistic ultrasonic behavior)
          if (Math.random() < 0.06) {
            noEcho = true;
            distance = 0;
          } else {
            distance = detectedDist;
          }
        }

        const alert = !noEcho && distance > 0 && distance <= threshold;

        if (!noEcho && distance > 0 && distance <= maxRange) {
          if (state.simClosestDist === null || distance < state.simClosestDist) {
            state.simClosestDist = distance;
            state.simClosestAngle = angle;
          }
        }

        const packet = parseTelemetryPacket({
          angle,
          distance: Number(distance.toFixed(1)),
          noEcho,
          alert,
          closestAngle: state.simClosestAngle ?? 0,
          closestDist: state.simClosestDist ?? 0,
          maxRange
        });

        if (packet) {
          applyTelemetry(packet);
        }

        // Advance servo angle (0° -> 180° -> 0°)
        let nextAngle = state.simAngle + state.simDir * state.simStep;
        if (nextAngle >= 180) {
          nextAngle = 180;
          state.simDir = -1;
        } else if (nextAngle <= 0) {
          nextAngle = 0;
          state.simDir = 1;
        }
        state.simAngle = nextAngle;
      }

      function startSimulator() {
        stopSimulator();
        disconnectWebSocket();
        state.mode = "sim";
        state.localResetActive = false;
        setConnectionBadge("simulation");
        btnDemo.classList.add("active");
        btnDemo.textContent = "Salir de Simulación";
        simControls.classList.add("visible");

        stepSimulator();
        state.simTimer = setInterval(stepSimulator, 95);
      }

      function stopSimulator() {
        if (state.simTimer !== null) {
          clearInterval(state.simTimer);
          state.simTimer = null;
        }
      }

      function toggleDemoMode() {
        if (state.mode === "sim") {
          stopSimulator();
          state.mode = "ws";
          btnDemo.classList.remove("active");
          btnDemo.textContent = "Modo Demo / Simulador";
          simControls.classList.remove("visible");
          connectWebSocket();
        } else {
          startSimulator();
        }
      }

      function resetClosestRecord() {
        state.closestAngle = null;
        state.closestDist = null;
        state.simClosestAngle = null;
        state.simClosestDist = null;
        state.localResetActive = true;
        valClosestAngle.textContent = "--°";
        valClosestDist.textContent = "-- cm";

        if (state.mode === "ws" && state.ws && state.ws.readyState === WebSocket.OPEN) {
          try {
            state.ws.send(JSON.stringify({ cmd: "resetClosest" }));
          } catch {
            // Ignore send errors
          }
        }
      }

      // ---------- Responsive HiDPI Canvas ----------
      let canvasWidth = 0;
      let canvasHeight = 0;

      function resizeCanvas() {
        const rect = canvasWrap.getBoundingClientRect();
        const dpr = Math.min(window.devicePixelRatio || 1, 2);
        canvasWidth = Math.max(1, rect.width);
        canvasHeight = Math.max(1, rect.height);
        canvas.width = Math.round(canvasWidth * dpr);
        canvas.height = Math.round(canvasHeight * dpr);
        ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
      }

      if (typeof ResizeObserver !== "undefined") {
        new ResizeObserver(resizeCanvas).observe(canvasWrap);
      } else {
        window.addEventListener("resize", resizeCanvas);
      }
      resizeCanvas();

      // ---------- Radar Rendering (60 FPS) ----------
      function degToCanvasRad(deg) {
        // 0° -> right (0 rad), 90° -> top (-PI/2), 180° -> left (-PI)
        return (-deg * Math.PI) / 180;
      }

      function renderRadar(now) {
        requestAnimationFrame(renderRadar);

        // Smooth angular interpolation for fluid sweep line
        const diff = state.targetAngle - state.renderAngle;
        state.renderAngle += diff * 0.28;
        if (Math.abs(diff) < 0.05) state.renderAngle = state.targetAngle;

        const w = canvasWidth;
        const h = canvasHeight;
        ctx.clearRect(0, 0, w, h);

        // Compute semicircle geometry with safe padding for angle & cm labels
        const padX = Math.max(40, w * 0.08);
        const padTop = Math.max(30, h * 0.1);
        const padBottom = Math.max(28, h * 0.11);

        const maxRadiusByWidth = (w - padX * 2) / 2;
        const maxRadiusByHeight = h - padTop - padBottom;
        const radius = Math.max(40, Math.min(maxRadiusByWidth, maxRadiusByHeight));

        const cx = w / 2;
        const cy = h - padBottom;

        const accentRgb = state.alert ? "255, 59, 78" : "0, 230, 118";
        const gridColor = state.alert ? "rgba(255, 59, 78, 0.22)" : "rgba(0, 230, 118, 0.2)";
        const textColor = state.alert ? "rgba(255, 165, 175, 0.85)" : "rgba(145, 235, 190, 0.8)";

        // 1. Concentric range arcs (25%, 50%, 75%, 100%)
        const rings = 4;
        ctx.lineWidth = 1;
        for (let i = 1; i <= rings; i++) {
          const r = (radius * i) / rings;
          ctx.beginPath();
          ctx.arc(cx, cy, r, Math.PI, 0, false);
          ctx.strokeStyle = i === rings ? `rgba(${accentRgb}, 0.45)` : gridColor;
          ctx.stroke();

          // Distance labels (cm) along the baseline (right side) & top
          const cmVal = Math.round((state.maxRange * i) / rings);
          ctx.font = `${Math.max(10, Math.round(radius * 0.042))}px ui-monospace, Consolas, monospace`;
          ctx.fillStyle = textColor;
          ctx.textAlign = "center";
          ctx.textBaseline = "top";
          ctx.fillText(`${cmVal}cm`, cx + r, cy + 7);
          if (i < rings) {
            ctx.fillText(`${cmVal}`, cx - r, cy + 7);
          }
        }

        // Baseline (0° to 180°)
        ctx.beginPath();
        ctx.moveTo(cx - radius, cy);
        ctx.lineTo(cx + radius, cy);
        ctx.strokeStyle = `rgba(${accentRgb}, 0.45)`;
        ctx.lineWidth = 1.25;
        ctx.stroke();

        // 2. Radial guide lines every 30° + angle labels
        const fontSize = Math.max(10, Math.round(radius * 0.048));
        ctx.font = `600 ${fontSize}px ui-monospace, Consolas, monospace`;
        ctx.fillStyle = textColor;

        for (let deg = 0; deg <= 180; deg += 30) {
          const rad = degToCanvasRad(deg);
          const xEnd = cx + Math.cos(rad) * radius;
          const yEnd = cy + Math.sin(rad) * radius;

          if (deg > 0 && deg < 180) {
            ctx.beginPath();
            ctx.moveTo(cx, cy);
            ctx.lineTo(xEnd, yEnd);
            ctx.strokeStyle = gridColor;
            ctx.lineWidth = 1;
            ctx.stroke();
          }

          // Label slightly outside the outer arc
          const labelOffset = Math.max(14, radius * 0.065);
          const lx = cx + Math.cos(rad) * (radius + labelOffset);
          const ly = cy + Math.sin(rad) * (radius + labelOffset);

          ctx.textAlign = deg === 0 ? "left" : deg === 180 ? "right" : "center";
          ctx.textBaseline = deg === 90 ? "bottom" : "middle";
          const nudgeX = deg === 0 ? -4 : deg === 180 ? 4 : 0;
          ctx.fillText(`${deg}°`, lx + nudgeX, ly);
        }

        // 3. Phosphor Sweep Fade-Out Trail (sector wedges)
        // Prune expired trail points
        while (state.trail.length > 0 && now - state.trail[0].createdAt > state.trailLifetimeMs) {
          state.trail.shift();
        }

        const sweepSpanDeg = 28;
        const steps = 18;
        for (let s = 0; s < steps; s++) {
          const frac0 = s / steps;
          const frac1 = (s + 1) / steps;
          const a0 = state.renderAngle - state.sweepDir * (frac0 * sweepSpanDeg);
          const a1 = state.renderAngle - state.sweepDir * (frac1 * sweepSpanDeg);

          if ((a0 < 0 && a1 < 0) || (a0 > 180 && a1 > 180)) continue;

          const c0 = Math.max(0, Math.min(180, a0));
          const c1 = Math.max(0, Math.min(180, a1));
          const r0 = degToCanvasRad(c0);
          const r1 = degToCanvasRad(c1);

          const alpha = (1 - frac0) * (1 - frac0) * 0.24;
          ctx.beginPath();
          ctx.moveTo(cx, cy);
          ctx.arc(cx, cy, radius, Math.min(r0, r1), Math.max(r0, r1), false);
          ctx.closePath();
          ctx.fillStyle = `rgba(${accentRgb}, ${alpha.toFixed(3)})`;
          ctx.fill();
        }

        // 4. Persistent Object Blips with progressive fade-out
        state.blips = state.blips.filter((b) => now - b.createdAt < state.blipLifetimeMs);

        for (const blip of state.blips) {
          const age = now - blip.createdAt;
          const life = 1 - age / state.blipLifetimeMs; // 1 -> 0
          const alpha = Math.pow(life, 1.4);

          const normDist = Math.min(1, blip.distance / state.maxRange);
          const r = normDist * radius;
          const rad = degToCanvasRad(blip.angle);
          const bx = cx + Math.cos(rad) * r;
          const by = cy + Math.sin(rad) * r;

          const rgb = blip.alert ? "255, 59, 78" : "0, 230, 118";

          // Outer glow halo
          const glowRadius = 11 + (1 - life) * 5;
          const grad = ctx.createRadialGradient(bx, by, 0, bx, by, glowRadius);
          grad.addColorStop(0, `rgba(${rgb}, ${(alpha * 0.85).toFixed(3)})`);
          grad.addColorStop(0.5, `rgba(${rgb}, ${(alpha * 0.25).toFixed(3)})`);
          grad.addColorStop(1, `rgba(${rgb}, 0)`);

          ctx.beginPath();
          ctx.arc(bx, by, glowRadius, 0, Math.PI * 2);
          ctx.fillStyle = grad;
          ctx.fill();

          // Core blip dot
          ctx.beginPath();
          ctx.arc(bx, by, 3.6, 0, Math.PI * 2);
          ctx.fillStyle = `rgba(${rgb}, ${Math.min(1, alpha + 0.15).toFixed(3)})`;
          ctx.fill();
        }

        // 5. Active Sweep Line
        const sweepRad = degToCanvasRad(state.renderAngle);
        const sx = cx + Math.cos(sweepRad) * radius;
        const sy = cy + Math.sin(sweepRad) * radius;

        ctx.save();
        ctx.beginPath();
        ctx.moveTo(cx, cy);
        ctx.lineTo(sx, sy);
        ctx.strokeStyle = `rgba(${accentRgb}, 0.95)`;
        ctx.lineWidth = 2.4;
        ctx.shadowColor = `rgba(${accentRgb}, 0.85)`;
        ctx.shadowBlur = 12;
        ctx.stroke();
        ctx.restore();

        // 6. Center Origin Pivot (HC-SR04 mount)
        ctx.beginPath();
        ctx.arc(cx, cy, 5, 0, Math.PI * 2);
        ctx.fillStyle = `rgb(${accentRgb})`;
        ctx.fill();
        ctx.beginPath();
        ctx.arc(cx, cy, 9, 0, Math.PI * 2);
        ctx.strokeStyle = `rgba(${accentRgb}, 0.45)`;
        ctx.lineWidth = 1.5;
        ctx.stroke();
      }

      // ---------- Event Listeners ----------
      btnDemo.addEventListener("click", toggleDemoMode);
      btnResetClosest.addEventListener("click", resetClosestRecord);

      simStepSelect.addEventListener("change", () => {
        state.simStep = Number(simStepSelect.value) || 5;
      });

      simThresholdSelect.addEventListener("change", () => {
        state.simThreshold = Number(simThresholdSelect.value) || 30;
      });

      // ---------- Bootstrap ----------
      connectWebSocket();
      requestAnimationFrame(renderRadar);
    })();
  </script>
</body>
</html>
)rawliteral";

#endif // WEB_INTERFACE_H
