#ifndef DASHBOARD_HTML_H
#define DASHBOARD_HTML_H

#include <Arduino.h>

// Dashboard HTML - Part 1 (Header and CSS)
const char DASHBOARD_HTML_PART1[] PROGMEM = R"HTMLDELIM(<!DOCTYPE html>
<html>
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Thermal Cooler Dashboard</title>
  <script src="https://cdn.jsdelivr.net/npm/chart.js@4.4.0/dist/chart.umd.min.js"></script>
  <style>
    body { font-family: Arial, sans-serif; margin: 0; background: #1a1a2e; color: #eee; }
    .container { max-width: 1200px; margin: 0 auto; padding: 20px; }
    h1 { text-align: center; color: #fff; margin-bottom: 30px; }
    .grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(350px, 1fr)); gap: 20px; }
    .card { background: #16213e; border-radius: 8px; padding: 20px; box-shadow: 0 4px 6px rgba(0,0,0,0.3); }
    .chart-container { position: relative; height: 250px; }
    .controls { display: flex; flex-direction: column; gap: 15px; }
    .control-row { display: flex; align-items: center; gap: 10px; }
    .toggle { width: 50px; height: 26px; background: #333; border-radius: 13px; cursor: pointer; transition: 0.3s; position: relative; }
    .toggle.on { background: #4CAF50; }
    .toggle::after { content: ''; position: absolute; width: 22px; height: 22px; border-radius: 50%; background: white; top: 2px; left: 2px; transition: 0.3s; }
    .toggle.on::after { left: 26px; }
    .slider { flex: 1; }
    button { padding: 10px 20px; background: #0f4c75; border: none; border-radius: 4px; color: #fff; cursor: pointer; font-size: 16px; }
    button:hover { background: #1b6aa8; }
    .status { display: flex; justify-content: space-between; margin-bottom: 15px; font-size: 14px; }
    .status strong { font-size: 18px; color: #4CAF50; }
    label { font-weight: bold; min-width: 80px; }
    input[type="range"] { accent-color: #4CAF50; }
    .threshold-text { font-size: 12px; color: #aaa; margin-top: 10px; }
  </style>
</head>
<body>
)HTMLDELIM";

// Dashboard HTML - Part 2 (Charts)
const char DASHBOARD_HTML_PART2[] PROGMEM = R"HTMLDELIM(
<div class="container">
  <h1>Thermal Cooler Dashboard</h1>

  <!-- Temperature and RPM Charts -->
  <div class="grid">
    <div class="card">
      <h3>Temperature Sensor 1</h3>
      <div class="chart-container">
        <canvas id="temp1Chart"></canvas>
      </div>
      <div class="status">
        <span>Current:</span>
        <strong id="temp1Value">--</strong>
      </div>
    </div>

    <div class="card">
      <h3>Temperature Sensor 2</h3>
      <div class="chart-container">
        <canvas id="temp2Chart"></canvas>
      </div>
      <div class="status">
        <span>Current:</span>
        <strong id="temp2Value">--</strong>
      </div>
    </div>

    <div class="card">
      <h3>Fan RPM</h3>
      <div class="chart-container">
        <canvas id="fanRpmChart"></canvas>
      </div>
      <div class="status">
        <span>Current:</span>
        <strong id="fanRpmValue">--</strong>
      </div>
    </div>
  </div>
)HTMLDELIM";

// Dashboard HTML - Part 3 (Controls)
const char DASHBOARD_HTML_PART3[] PROGMEM = R"HTMLDELIM(
  <!-- Controls -->
  <div class="grid" style="margin-top: 30px;">
    <div class="card">
      <h3>Pump Control</h3>
      <div class="controls">
        <div class="control-row">
          <label>Power:</label>
          <div class="toggle" id="pumpToggle" onclick="togglePump()"></div>
        </div>
        <div class="control-row">
          <label>Speed:</label>
          <input type="range" min="0" max="255" value="255" class="slider" id="pumpSlider" oninput="setPumpSpeed(this.value)">
          <span id="pumpSpeedValue" style="min-width: 40px;">255</span>
        </div>
      </div>
    </div>

    <div class="card">
      <h3>Fan Control</h3>
      <div class="controls">
        <div class="control-row">
          <label>Power:</label>
          <div class="toggle" id="fanToggle" onclick="toggleFan()"></div>
        </div>
        <div class="control-row">
          <label>Speed:</label>
          <button onclick="adjustFan('down')">-</button>
          <span id="fanSpeedValue" style="flex: 1; text-align: center; font-size: 18px; font-weight: bold;">0</span>
          <button onclick="adjustFan('up')">+</button>
        </div>
      </div>
    </div>

    <div class="card">
      <h3>Automatic Control</h3>
      <div class="controls">
        <div class="control-row">
          <label>Auto Mode:</label>
          <div class="toggle" id="autoToggle" onclick="toggleAuto()"></div>
        </div>
        <div class="threshold-text">
          <p><strong>Thresholds:</strong></p>
          <p>Temp1: <span id="temp1Low">30</span>-<span id="temp1High">40</span>&deg;C</p>
          <p>Temp2: <span id="temp2Low">35</span>-<span id="temp2High">45</span>&deg;C</p>
        </div>
      </div>
    </div>
  </div>
</div>
)HTMLDELIM";

// Dashboard JavaScript
const char DASHBOARD_JS[] PROGMEM = R"HTMLDELIM(
<script>
// Global state
let charts = {};
let dataPoints = { temp1: [], temp2: [], fanRpm: [], labels: [] };
const MAX_POINTS = 60; // 1 minute of data at 1Hz

// Initialize charts
function initCharts() {
  const chartConfig = (label, color) => ({
    type: 'line',
    data: {
      labels: [],
      datasets: [{
        label: label,
        data: [],
        borderColor: color,
        backgroundColor: color + '33',
        tension: 0.4,
        fill: true
      }]
    },
    options: {
      responsive: true,
      maintainAspectRatio: false,
      animation: false,
      plugins: { legend: { display: false } },
      scales: {
        x: { display: false },
        y: { beginAtZero: false }
      }
    }
  });

  charts.temp1 = new Chart(document.getElementById('temp1Chart'), chartConfig('Temp 1', '#ff6384'));
  charts.temp2 = new Chart(document.getElementById('temp2Chart'), chartConfig('Temp 2', '#36a2eb'));
  charts.fanRpm = new Chart(document.getElementById('fanRpmChart'), chartConfig('Fan RPM', '#4bc0c0'));
}

// Update charts with new data
function updateCharts(data) {
  const timestamp = new Date().toLocaleTimeString();

  dataPoints.labels.push(timestamp);
  dataPoints.temp1.push(data.temp1);
  dataPoints.temp2.push(data.temp2);
  dataPoints.fanRpm.push(data.fanRpm);

  // Keep only last MAX_POINTS
  if (dataPoints.labels.length > MAX_POINTS) {
    dataPoints.labels.shift();
    dataPoints.temp1.shift();
    dataPoints.temp2.shift();
    dataPoints.fanRpm.shift();
  }

  charts.temp1.data.labels = dataPoints.labels;
  charts.temp1.data.datasets[0].data = dataPoints.temp1;
  charts.temp1.update('none');

  charts.temp2.data.labels = dataPoints.labels;
  charts.temp2.data.datasets[0].data = dataPoints.temp2;
  charts.temp2.update('none');

  charts.fanRpm.data.labels = dataPoints.labels;
  charts.fanRpm.data.datasets[0].data = dataPoints.fanRpm;
  charts.fanRpm.update('none');

  // Update current values
  document.getElementById('temp1Value').textContent = data.temp1.toFixed(1) + '&deg;C';
  document.getElementById('temp2Value').textContent = data.temp2.toFixed(1) + '&deg;C';
  document.getElementById('fanRpmValue').textContent = data.fanRpm + ' RPM';
}

// Fetch sensor data
async function fetchData() {
  try {
    const response = await fetch('/api/sensors');
    const data = await response.json();
    updateCharts(data);

    const stateResponse = await fetch('/api/state');
    const state = await stateResponse.json();
    updateUI(state);
  } catch (error) {
    console.error('Fetch error:', error);
  }
}

// Update UI controls from state
function updateUI(state) {
  document.getElementById('pumpToggle').classList.toggle('on', state.pumpEnabled);
  document.getElementById('fanToggle').classList.toggle('on', state.fanEnabled);
  document.getElementById('autoToggle').classList.toggle('on', state.autoMode);
  document.getElementById('pumpSpeedValue').textContent = state.pumpPwm;
  document.getElementById('pumpSlider').value = state.pumpPwm;
  document.getElementById('fanSpeedValue').textContent = state.fanPwm;

  if (state.autoConfig) {
    document.getElementById('temp1Low').textContent = state.autoConfig.temp1_low;
    document.getElementById('temp1High').textContent = state.autoConfig.temp1_high;
    document.getElementById('temp2Low').textContent = state.autoConfig.temp2_low;
    document.getElementById('temp2High').textContent = state.autoConfig.temp2_high;
  }
}

// Control functions
async function togglePump() {
  const toggle = document.getElementById('pumpToggle');
  const enabled = !toggle.classList.contains('on');
  await fetch('/api/pump', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ enabled: enabled, pwm: parseInt(document.getElementById('pumpSlider').value) })
  });
  fetchData();
}

async function toggleFan() {
  const toggle = document.getElementById('fanToggle');
  const enabled = !toggle.classList.contains('on');
  await fetch('/api/fan', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ enabled: enabled })
  });
  fetchData();
}

async function setPumpSpeed(value) {
  document.getElementById('pumpSpeedValue').textContent = value;
  await fetch('/api/pump', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ enabled: true, pwm: parseInt(value) })
  });
}

async function adjustFan(direction) {
  await fetch('/api/fan/adjust', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ direction: direction })
  });
  fetchData();
}

async function toggleAuto() {
  const toggle = document.getElementById('autoToggle');
  const enabled = !toggle.classList.contains('on');
  await fetch('/api/auto', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ enabled: enabled })
  });
  fetchData();
}

// Initialize on load
window.addEventListener('load', () => {
  initCharts();
  fetchData();
  setInterval(fetchData, 1000); // Poll every second
});
</script>
</body>
</html>
)HTMLDELIM";

#endif // DASHBOARD_HTML_H
