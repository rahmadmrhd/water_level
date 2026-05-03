#pragma once

#include <Arduino.h>

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1" />
  <title>Water Level IoT (Wokwi)</title>
  <style>
    @import url("https://fonts.googleapis.com/css2?family=Sora:wght@400;600;700&family=JetBrains+Mono:wght@600&display=swap");

    :root {
      --bg-start: #05213f;
      --bg-end: #0a3f63;
      --panel: rgba(7, 23, 45, 0.64);
      --panel-border: rgba(148, 184, 255, 0.28);
      --text: #f8fbff;
      --muted: #b7cae7;
      --accent: #41d6ff;
      --accent-2: #3aff9d;
      --danger: #ff7a8a;
      --line: rgba(167, 191, 226, 0.2);
      --shadow: 0 24px 52px rgba(1, 9, 24, 0.45);
    }

    * {
      box-sizing: border-box;
    }

    body {
      margin: 0;
      min-height: 100dvh;
      padding: 20px;
      font-family: "Sora", "Trebuchet MS", sans-serif;
      color: var(--text);
      background:
        radial-gradient(circle at 12% 15%, rgba(82, 189, 255, 0.22), transparent 36%),
        radial-gradient(circle at 88% 82%, rgba(58, 255, 157, 0.18), transparent 32%),
        linear-gradient(145deg, var(--bg-start), var(--bg-end));
      overflow-x: hidden;
      position: relative;
    }

    body::before,
    body::after {
      content: "";
      position: fixed;
      pointer-events: none;
      border-radius: 999px;
      filter: blur(3px);
      z-index: 0;
    }

    body::before {
      width: 260px;
      height: 260px;
      top: -80px;
      right: -40px;
      background: rgba(65, 214, 255, 0.25);
      animation: floatA 10s ease-in-out infinite;
    }

    body::after {
      width: 220px;
      height: 220px;
      bottom: -90px;
      left: -60px;
      background: rgba(58, 255, 157, 0.2);
      animation: floatB 12s ease-in-out infinite;
    }

    .dashboard {
      width: min(980px, 100%);
      margin: 0 auto;
      display: grid;
      grid-template-columns: minmax(320px, 1.2fr) minmax(280px, 0.8fr);
      gap: 18px;
      position: relative;
      z-index: 1;
      animation: riseIn 0.65s ease both;
    }

    .panel {
      background: var(--panel);
      border: 1px solid var(--panel-border);
      border-radius: 24px;
      box-shadow: var(--shadow);
      backdrop-filter: blur(14px);
      -webkit-backdrop-filter: blur(14px);
      padding: 22px;
    }

    .top {
      display: flex;
      justify-content: space-between;
      align-items: flex-start;
      gap: 12px;
    }

    .eyebrow {
      margin: 0;
      font-size: 11px;
      letter-spacing: 0.18em;
      text-transform: uppercase;
      color: rgba(196, 220, 255, 0.92);
    }

    h1 {
      margin: 8px 0 0;
      font-size: clamp(24px, 4vw, 32px);
      letter-spacing: -0.02em;
    }

    .subtitle {
      margin: 6px 0 0;
      font-size: 13px;
      color: var(--muted);
    }

    .ws-pill {
      display: inline-flex;
      align-items: center;
      gap: 8px;
      padding: 9px 12px;
      border-radius: 999px;
      font-size: 12px;
      font-weight: 700;
      border: 1px solid transparent;
      white-space: nowrap;
      transition: 0.25s ease;
    }

    .ws-pill .dot {
      width: 8px;
      height: 8px;
      border-radius: 999px;
      background: currentColor;
      box-shadow: 0 0 0 0 currentColor;
      animation: pulseDot 1.9s infinite;
    }

    .ws-pill.pending {
      color: #ffe392;
      background: rgba(239, 181, 34, 0.15);
      border-color: rgba(255, 234, 163, 0.28);
    }

    .ws-pill.connected {
      color: #93ffd5;
      background: rgba(52, 203, 136, 0.16);
      border-color: rgba(147, 255, 213, 0.34);
    }

    .ws-pill.disconnected,
    .ws-pill.error {
      color: #ffb0bd;
      background: rgba(255, 83, 114, 0.15);
      border-color: rgba(255, 185, 197, 0.34);
    }

    .level-board {
      margin-top: 20px;
      padding: 16px;
      border-radius: 18px;
      background: linear-gradient(145deg, rgba(95, 159, 255, 0.15), rgba(67, 240, 194, 0.1));
      border: 1px solid rgba(176, 218, 255, 0.18);
    }

    .level-value {
      display: flex;
      align-items: baseline;
      justify-content: space-between;
      gap: 10px;
      margin-bottom: 12px;
    }

    .level-value strong {
      font-family: "JetBrains Mono", monospace;
      font-size: clamp(42px, 10vw, 62px);
      line-height: 1;
      letter-spacing: -0.03em;
      text-shadow: 0 8px 24px rgba(56, 215, 255, 0.35);
    }

    .level-value span {
      font-size: 12px;
      color: var(--muted);
      text-transform: uppercase;
      letter-spacing: 0.14em;
    }

    .meter {
      position: relative;
      height: 18px;
      border-radius: 999px;
      background: rgba(255, 255, 255, 0.14);
      overflow: hidden;
      border: 1px solid rgba(188, 220, 255, 0.2);
    }

    .meter::after {
      content: "";
      position: absolute;
      inset: 0;
      background: linear-gradient(120deg, transparent 0%, rgba(255, 255, 255, 0.24) 46%, transparent 92%);
      transform: translateX(-100%);
      animation: sweep 2.8s linear infinite;
      pointer-events: none;
    }

    .fill {
      height: 100%;
      width: 0%;
      border-radius: inherit;
      background: linear-gradient(90deg, var(--accent), var(--accent-2));
      box-shadow: 0 0 16px rgba(61, 224, 255, 0.6);
      transition: width 0.35s cubic-bezier(0.22, 1, 0.36, 1);
    }

    .kpi-grid {
      margin-top: 16px;
      display: grid;
      grid-template-columns: 1fr 1fr;
      gap: 10px;
    }

    .kpi {
      padding: 12px;
      border-radius: 14px;
      border: 1px solid var(--line);
      background: rgba(7, 18, 36, 0.36);
    }

    .kpi > span {
      display: block;
      font-size: 11px;
      color: var(--muted);
      text-transform: uppercase;
      letter-spacing: 0.09em;
      margin-bottom: 7px;
    }

    .kpi strong {
      font-size: 16px;
      font-weight: 700;
      color: #e8f4ff;
    }

    .kpi inline-mode{
      display: flex;
      gap: 4px;
      align-items: center;
    }

    .threshold-inline {
      display: inline-flex;
      align-items: baseline;
      gap: 6px;
      white-space: nowrap;
      font-family: "JetBrains Mono", monospace;
      letter-spacing: 0.01em;
    }

    .badge {
      display: inline-flex;
      align-items: center;
      justify-content: center;
      min-width: 72px;
      padding: 6px 11px;
      border-radius: 999px;
      font-weight: 700;
      font-size: 12px;
      letter-spacing: 0.05em;
      border: 1px solid transparent;
    }

    .ok {
      color: #94ffd8;
      background: rgba(52, 203, 136, 0.17);
      border-color: rgba(148, 255, 216, 0.4);
    }

    .warn {
      color: #ffb5c1;
      background: rgba(255, 77, 109, 0.18);
      border-color: rgba(255, 181, 193, 0.4);
    }

    .control-panel h2 {
      margin-top: 0;
      margin-bottom: 4px;
      font-size: 20px;
    }

    .control-sub {
      margin: 0;
      color: var(--muted);
      font-size: 13px;
    }

    .controls {
      margin-top: 14px;
      display: grid;
      gap: 14px;
    }

    .control-card {
      border-radius: 14px;
      border: 1px solid var(--line);
      background: rgba(9, 20, 38, 0.45);
      padding: 12px;
    }

    .control-title {
      display: flex;
      justify-content: space-between;
      align-items: center;
      gap: 10px;
      margin-bottom: 8px;
      font-size: 13px;
      color: #d6e7ff;
    }

    .control-row {
      display: flex;
      gap: 12px;
      align-items: center;
    }

    .control-row input[type="number"] {
      width: 84px;
      padding: 8px 10px;
      border-radius: 10px;
      border: 1px solid rgba(173, 206, 244, 0.34);
      background: rgba(4, 13, 27, 0.75);
      color: #ecf5ff;
      font-size: 14px;
      font-family: "JetBrains Mono", monospace;
      text-align: center;
    }

    .control-row input[type="number"]:focus {
      outline: 2px solid rgba(65, 214, 255, 0.5);
      outline-offset: 1px;
    }

    input[type="range"] {
      width: 100%;
      accent-color: var(--accent);
    }

    .hint {
      margin: 2px 0 0;
      font-size: 12px;
      color: var(--muted);
      line-height: 1.45;
    }

    .action-row {
      display: grid;
      grid-template-columns: 1fr 1fr;
      gap: 10px;
      margin-top: 4px;
    }

    button {
      border: 0;
      font-weight: 700;
      border-radius: 11px;
      padding: 10px 12px;
      cursor: pointer;
      color: #082340;
      background: linear-gradient(135deg, #57d5ff, #80f6b6);
      transition: transform 0.2s ease, box-shadow 0.2s ease, opacity 0.2s ease;
      box-shadow: 0 8px 20px rgba(68, 226, 255, 0.35);
      font-size: 13px;
    }

    button:hover {
      transform: translateY(-1px);
      box-shadow: 0 10px 22px rgba(68, 226, 255, 0.4);
    }

    button.secondary {
      color: #ddefff;
      background: linear-gradient(135deg, #2b3f6a, #344b7e);
      box-shadow: 0 8px 18px rgba(16, 28, 54, 0.45);
    }

    button:disabled {
      opacity: 0.48;
      cursor: not-allowed;
      transform: none;
      box-shadow: none;
    }

    @media (max-width: 860px) {
      .dashboard {
        grid-template-columns: 1fr;
      }

      .top {
        flex-direction: column;
        align-items: flex-start;
      }

      .kpi-grid {
        grid-template-columns: 1fr;
      }
    }

    @media (max-width: 480px) {
      body {
        padding: 14px;
      }

      .panel {
        padding: 16px;
        border-radius: 18px;
      }

      .action-row {
        grid-template-columns: 1fr;
      }
    }

    @keyframes riseIn {
      from {
        opacity: 0;
        transform: translateY(16px);
      }
      to {
        opacity: 1;
        transform: translateY(0);
      }
    }

    @keyframes pulseDot {
      0% {
        box-shadow: 0 0 0 0 currentColor;
      }
      70% {
        box-shadow: 0 0 0 8px rgba(255, 255, 255, 0);
      }
      100% {
        box-shadow: 0 0 0 0 rgba(255, 255, 255, 0);
      }
    }

    @keyframes sweep {
      100% {
        transform: translateX(110%);
      }
    }

    @keyframes floatA {
      0%, 100% {
        transform: translate3d(0, 0, 0);
      }
      50% {
        transform: translate3d(-16px, 14px, 0);
      }
    }

    @keyframes floatB {
      0%, 100% {
        transform: translate3d(0, 0, 0);
      }
      50% {
        transform: translate3d(16px, -12px, 0);
      }
    }
  </style>
</head>
<body>
  <main class="dashboard">
    <section class="panel live-panel">
      <header class="top">
        <div>
          <p class="eyebrow">Smart Tank Monitor</p>
          <h1>IoT Water Level</h1>
          <p class="subtitle">ESP32 + HC-SR04 + Relay</p>
        </div>
        <div id="wsPill" class="ws-pill pending">
          <span class="dot"></span>
          <span id="wsStatus">Connecting...</span>
        </div>
      </header>

      <div class="level-board">
        <div class="level-value">
          <strong id="level">0%</strong>
          <span>Current Level</span>
        </div>
        <div class="meter">
          <div class="fill" id="fillBar"></div>
        </div>
      </div>

      <div class="kpi-grid">
        <div class="kpi">
          <span>Distance</span>
          <strong id="distance">0.00 cm</strong>
        </div>
        <div class="kpi">
          <span>Mode</span>
          <div class="inline-mode">
            <strong id="modeLabel">
              AUTO
            </strong>
            <span id="motorBadge1" class="badge warn">OFF</span>
          </div>
        </div>
        <div class="kpi">
          <span>Threshold ON</span>
          <strong>
            <span id="thresholdOn">30</span>%
          </strong>
        </div>
        <div class="kpi">
          <span>Threshold OFF</span>
          <strong>
            <span id="thresholdOff">70</span>%
          </strong>
        </div>
      </div>
    </section>

    <section class="panel control-panel">
      <h2>Motor Control</h2>

      <div class="controls">
        <div class="control-card">
          <div class="control-title">
            <span>Threshold ON</span>
            <strong><span id="thresholdOnValue">30</span>%</strong>
          </div>
          <div class="control-row">
            <input type="range" id="thresholdOnSlider" min="0" max="100" value="30" oninput="handleThresholdOnSliderInput()" />
            <input type="number" id="thresholdOnInput" min="0" max="100" value="30" />
          </div>
        </div>

        <div class="control-card">
          <div class="control-title">
            <span>Threshold OFF</span>
            <strong><span id="thresholdOffValue">70</span>%</strong>
          </div>
          <div class="control-row">
            <input type="range" id="thresholdOffSlider" min="0" max="100" value="70" oninput="handleThresholdOffSliderInput()" />
            <input type="number" id="thresholdOffInput" min="0" max="100" value="70" />
          </div>
        </div>

        <div class="control-card">
          <div class="control-title">
            <span>Motor Pump</span>
            <span id="motorBadge" class="badge warn">OFF</span>
          </div>
          <div class="action-row">
            <button id="modeBtn" class="secondary" onclick="toggleMode()">Use Manual</button>
            <button id="manualMotorBtn" onclick="toggleManualMotor()" disabled>Toggle Motor</button>
          </div>
          <p class="hint">AUTO: motor ON saat level <= threshold ON, OFF saat level >= threshold OFF.</p>
          <p class="hint">MANUAL: tombol Toggle Motor aktif.</p>
        </div>
      </div>
    </section>
  </main>

  <script>
    let ws;
    let autoMode = true;
    let lastSentThresholdOn = null;
    let lastSentThresholdOff = null;

    function connectWebSocket() {
      const wsPort = location.port === "8180" ? "8181" : "81";
      const wsUrl = `ws://${location.hostname}:${wsPort}/`;
      ws = new WebSocket(wsUrl);
      const wsPill = document.getElementById("wsPill");

      ws.onopen = () => {
        document.getElementById("wsStatus").innerText = "Connected";
        wsPill.className = "ws-pill connected";
      };

      ws.onclose = () => {
        document.getElementById("wsStatus").innerText = "Disconnected";
        wsPill.className = "ws-pill disconnected";
        setTimeout(connectWebSocket, 1000);
      };

      ws.onerror = () => {
        document.getElementById("wsStatus").innerText = "Error";
        wsPill.className = "ws-pill error";
      };

      ws.onmessage = (event) => {
        const data = JSON.parse(event.data);

        const level = Number(data.levelPercent || 0);
        document.getElementById("level").innerText = `${level}%`;
        document.getElementById("fillBar").style.width = `${Math.max(0, Math.min(100, level))}%`;

        if (data.sensorValid) {
          document.getElementById("distance").innerText = `${Number(data.distanceCm).toFixed(2)} cm`;
        } else {
          document.getElementById("distance").innerText = "Invalid reading";
        }

        const motorBadge = document.getElementById("motorBadge");
        const motorBadge1 = document.getElementById("motorBadge1");
        if (data.motorOn) {
          motorBadge.innerText = "ON";
          motorBadge.className = "badge ok";
          motorBadge1.innerText = "ON";
          motorBadge1.className = "badge ok";
        } else {
          motorBadge.innerText = "OFF";
          motorBadge.className = "badge warn";
          motorBadge1.innerText = "OFF";
          motorBadge1.className = "badge warn";
        }

        document.getElementById("thresholdOn").innerText = data.thresholdOnPercent;
        document.getElementById("thresholdOff").innerText = data.thresholdOffPercent;
        document.getElementById("thresholdOnValue").innerText = data.thresholdOnPercent;
        document.getElementById("thresholdOffValue").innerText = data.thresholdOffPercent;

        const thresholdOnInput = document.getElementById("thresholdOnInput");
        const thresholdOnSlider = document.getElementById("thresholdOnSlider");
        const thresholdOffInput = document.getElementById("thresholdOffInput");
        const thresholdOffSlider = document.getElementById("thresholdOffSlider");

        if (document.activeElement !== thresholdOnInput) {
          thresholdOnInput.value = data.thresholdOnPercent;
        }
        if (document.activeElement !== thresholdOnSlider) {
          thresholdOnSlider.value = data.thresholdOnPercent;
        }
        if (document.activeElement !== thresholdOffInput) {
          thresholdOffInput.value = data.thresholdOffPercent;
        }
        if (document.activeElement !== thresholdOffSlider) {
          thresholdOffSlider.value = data.thresholdOffPercent;
        }

        lastSentThresholdOn = Number(data.thresholdOnPercent);
        lastSentThresholdOff = Number(data.thresholdOffPercent);

        autoMode = Boolean(data.autoMode);
        document.getElementById("modeLabel").innerText = autoMode ? "AUTO" : "MANUAL";
        document.getElementById("modeBtn").innerText = autoMode ? "Use Manual" : "Use Auto";
        document.getElementById("manualMotorBtn").disabled = autoMode;
      };
    }

    function sendCommand(command) {
      if (ws && ws.readyState === WebSocket.OPEN) {
        ws.send(command);
      }
    }

    function clampThreshold(value) {
      if (!Number.isFinite(value)) {
        return 30;
      }
      return Math.max(0, Math.min(100, Math.round(value)));
    }

    function sendThresholdOn(value) {
      const safeValue = clampThreshold(value);
      if (lastSentThresholdOn === safeValue) {
        return;
      }
      lastSentThresholdOn = safeValue;
      sendCommand(`set_threshold_on:${safeValue}`);
    }

    function sendThresholdOff(value) {
      const safeValue = clampThreshold(value);
      if (lastSentThresholdOff === safeValue) {
        return;
      }
      lastSentThresholdOff = safeValue;
      sendCommand(`set_threshold_off:${safeValue}`);
    }

    function syncThresholdOnFromSlider() {
      const slider = document.getElementById("thresholdOnSlider");
      const input = document.getElementById("thresholdOnInput");
      input.value = clampThreshold(Number(slider.value));
    }

    function syncThresholdOnFromNumber() {
      const slider = document.getElementById("thresholdOnSlider");
      const input = document.getElementById("thresholdOnInput");
      const value = clampThreshold(Number(input.value));
      input.value = value;
      slider.value = value;
    }

    function handleThresholdOnSliderInput() {
      syncThresholdOnFromSlider();
      const value = Number(document.getElementById("thresholdOnSlider").value);
      sendThresholdOn(value);
    }

    function handleThresholdOnNumberChange() {
      syncThresholdOnFromNumber();
      const value = Number(document.getElementById("thresholdOnInput").value);
      sendThresholdOn(value);
    }

    function syncThresholdOffFromSlider() {
      const slider = document.getElementById("thresholdOffSlider");
      const input = document.getElementById("thresholdOffInput");
      input.value = clampThreshold(Number(slider.value));
    }

    function syncThresholdOffFromNumber() {
      const slider = document.getElementById("thresholdOffSlider");
      const input = document.getElementById("thresholdOffInput");
      const value = clampThreshold(Number(input.value));
      input.value = value;
      slider.value = value;
    }

    function handleThresholdOffSliderInput() {
      syncThresholdOffFromSlider();
      const value = Number(document.getElementById("thresholdOffSlider").value);
      sendThresholdOff(value);
    }

    function handleThresholdOffNumberChange() {
      syncThresholdOffFromNumber();
      const value = Number(document.getElementById("thresholdOffInput").value);
      sendThresholdOff(value);
    }

    function toggleMode() {
      sendCommand(autoMode ? "mode:manual" : "mode:auto");
    }

    function toggleManualMotor() {
      sendCommand("motor:toggle");
    }

    connectWebSocket();
    document.getElementById("thresholdOnInput").addEventListener("input", syncThresholdOnFromNumber);
    document.getElementById("thresholdOnInput").addEventListener("change", handleThresholdOnNumberChange);
    document.getElementById("thresholdOffInput").addEventListener("input", syncThresholdOffFromNumber);
    document.getElementById("thresholdOffInput").addEventListener("change", handleThresholdOffNumberChange);
  </script>
</body>
</html>
)rawliteral";
