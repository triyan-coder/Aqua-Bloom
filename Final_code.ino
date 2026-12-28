#include <WiFi.h>
#include <WebServer.h>

// ---------- HARDWARE ----------
const int SOIL_PIN = 34;
const int RELAY_PIN = 26;

// Soil sensor calibration
const int DRY_VALUE = 4095;
const int WET_VALUE = 825;

// HIGH-trigger relay
const int RELAY_ON = HIGH;
const int RELAY_OFF = LOW;

// Watering thresholds
const int START_WATERING = 40;
const int STOP_WATERING = 80;

// ---------- WIFI ----------
const char* ssid = "Mahade_DIY_Plant";
const char* password = "12345678";

WebServer server(80);

// ---------- SYSTEM VARIABLES ----------
int soilRaw = 0;
int moisturePercent = 0;

bool pumpOn = false;
bool autoMode = true;

String message = "System ready";

// ---------- WEB PAGE ----------
const char webpage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Smart Plant Watering</title>

<style>
* {
  box-sizing: border-box;
}

body {
  font-family: Arial, sans-serif;
  background: #f1f8f3;
  color: #20352a;
  text-align: center;
  margin: 0;
  padding: 18px;
}

.container {
  max-width: 430px;
  margin: auto;
}

h2 {
  margin-bottom: 5px;
}

.subtitle {
  color: #718078;
  margin-bottom: 22px;
}

.card {
  background: white;
  padding: 20px;
  border-radius: 20px;
  margin-bottom: 18px;
  box-shadow: 0 4px 15px rgba(0,0,0,0.07);
}

.gauge {
  width: 210px;
  height: 210px;
  border-radius: 50%;
  margin: 18px auto;
  display: flex;
  align-items: center;
  justify-content: center;
  background: conic-gradient(#28a66a 0%, #e6eee8 0%);
  position: relative;
}

.gauge::before {
  content: "";
  position: absolute;
  width: 165px;
  height: 165px;
  border-radius: 50%;
  background: white;
}

.gauge-content {
  position: relative;
  z-index: 1;
}

.percent {
  font-size: 43px;
  font-weight: bold;
}

.label {
  color: #718078;
  font-size: 14px;
}

.status {
  font-size: 20px;
  font-weight: bold;
  margin-top: 12px;
}

.buttons {
  display: flex;
  gap: 10px;
  margin-top: 15px;
}

button {
  flex: 1;
  border: none;
  padding: 14px 8px;
  border-radius: 12px;
  font-size: 15px;
  font-weight: bold;
  cursor: pointer;
}

.auto {
  background: #16834b;
  color: white;
}

.manual {
  background: #e5eee8;
  color: #20352a;
}

.pumpOn {
  background: #16834b;
  color: white;
}

.pumpOff {
  background: #e4e9e5;
  color: #20352a;
}

button:disabled {
  opacity: 0.5;
  cursor: not-allowed;
}

.row {
  display: flex;
  justify-content: space-between;
  align-items: center;
  padding: 12px 0;
  border-bottom: 1px solid #edf1ee;
  gap: 10px;
  text-align: left;
}

.row:last-child {
  border-bottom: none;
}

.badge {
  background: #e5f6eb;
  color: #16834b;
  padding: 7px 12px;
  border-radius: 20px;
  font-weight: bold;
}

.small {
  color: #718078;
  font-size: 13px;
  margin-top: 15px;
}

.note {
  font-size: 13px;
  line-height: 1.5;
  color: #66766b;
}
</style>
</head>

<body>
<div class="container">

<h2>Smart Plant Watering</h2>
<div class="subtitle">DIY Mahade </div>

<div class="card">
  <h3>Soil Moisture</h3>

  <div class="gauge" id="gauge">
    <div class="gauge-content">
      <div class="percent"><span id="moisture">--</span>%</div>
      <div class="label">Moisture Level</div>
    </div>
  </div>

  <div class="status" id="condition">Reading sensor...</div>
  <div class="small">Raw reading: <span id="raw">--</span></div>
</div>

<div class="card">
  <h3>Operating Mode</h3>

  <div class="buttons">
    <button id="autoBtn" class="auto" onclick="setMode('auto')">
      AUTO
    </button>

    <button id="manualBtn" class="manual" onclick="setMode('manual')">
      MANUAL
    </button>
  </div>

  <h3 style="margin-top:25px">Water Pump</h3>

  <div class="buttons">
    <button id="onBtn" class="pumpOn" onclick="setPump('on')">
      PUMP ON
    </button>

    <button id="offBtn" class="pumpOff" onclick="setPump('off')">
      PUMP OFF
    </button>
  </div>

  <div class="note" id="pumpMessage" style="margin-top:15px">
    Waiting for system status...
  </div>
</div>

<div class="card">
  <h3>System Status</h3>

  <div class="row">
    <span>Connection</span>
    <span class="badge" id="connection">Connecting</span>
  </div>

  <div class="row">
    <span>Current Mode</span>
    <strong id="mode">AUTO</strong>
  </div>

  <div class="row">
    <span>Water Pump</span>
    <strong id="pump">OFF</strong>
  </div>

  <div class="row">
    <span>Start Watering</span>
    <strong>Below 40%</strong>
  </div>

  <div class="row">
    <span>Stop Watering</span>
    <strong>At 60%</strong>
  </div>
</div>

<div class="small">Mahade DIY | ESP32 Plant Watering System</div>
</div>

<script>
let requestPending = false;

async function sendCommand(url) {
  if (requestPending) return;

  requestPending = true;

  try {
    const response = await fetch(url);
    if (!response.ok) throw new Error("Command failed");
    await updateData();
  } catch (error) {
    document.getElementById('connection').textContent = 'Error';
  } finally {
    requestPending = false;
  }
}

function setMode(mode) {
  sendCommand('/mode?value=' + mode);
}

function setPump(state) {
  sendCommand('/pump?value=' + state);
}

async function updateData() {
  if (requestPending) return;

  try {
    const response = await fetch('/data');
    if (!response.ok) throw new Error("No response");

    const data = await response.json();

    document.getElementById('moisture').textContent = data.moisture;
    document.getElementById('raw').textContent = data.raw;
    document.getElementById('condition').textContent = data.condition;
    document.getElementById('pump').textContent =
      data.pump ? 'ON' : 'OFF';
    document.getElementById('mode').textContent =
      data.auto ? 'AUTO' : 'MANUAL';
    document.getElementById('connection').textContent = 'Connected';
    document.getElementById('pumpMessage').textContent = data.message;

    document.getElementById('gauge').style.background =
      `conic-gradient(#28a66a ${data.moisture}%, #e6eee8 ${data.moisture}%)`;

    document.getElementById('autoBtn').className =
      data.auto ? 'auto' : 'manual';

    document.getElementById('manualBtn').className =
      data.auto ? 'manual' : 'auto';

    document.getElementById('onBtn').disabled =
      data.auto || data.moisture >= 60;

    document.getElementById('offBtn').disabled =
      data.auto || !data.pump;

  } catch (error) {
    document.getElementById('connection').textContent = 'Disconnected';
  }
}

setInterval(updateData, 1000);
updateData();
</script>

</body>
</html>
)rawliteral";

// ---------- SENSOR ----------
void readSoilSensor() {
  soilRaw = analogRead(SOIL_PIN);

  moisturePercent = map(
    soilRaw,
    DRY_VALUE,
    WET_VALUE,
    0,
    100
  );

  moisturePercent = constrain(moisturePercent, 0, 100);
}

String getCondition() {
  if (moisturePercent < 30) return "Dry Soil";
  if (moisturePercent < 70) return "Moist Soil";
  return "Wet Soil";
}

// ---------- PUMP CONTROL ----------
void setPumpState(bool state) {
  pumpOn = state;
  digitalWrite(RELAY_PIN, pumpOn ? RELAY_ON : RELAY_OFF);
}

void updateAutomaticWatering() {
  if (moisturePercent >= STOP_WATERING) {
    if (pumpOn) {
      setPumpState(false);
      message = "Target reached. Pump OFF.";
    }
    return;
  }

  if (autoMode) {
    if (moisturePercent < START_WATERING && !pumpOn) {
      setPumpState(true);
      message = "Soil dry. Watering started.";
    }
    else if (moisturePercent >= START_WATERING && pumpOn) {
      // Keep watering until 60% is reached.
      message = "Watering until 60% moisture.";
    }
    else if (!pumpOn) {
      message = "Soil moisture is sufficient.";
    }
  }
}

// ---------- WEB HANDLERS ----------
void handleRoot() {
  server.send_P(200, "text/html", webpage);
}

void handleData() {
  readSoilSensor();
  updateAutomaticWatering();

  String json = "{";
  json += "\"raw\":" + String(soilRaw) + ",";
  json += "\"moisture\":" + String(moisturePercent) + ",";
  json += "\"condition\":\"" + getCondition() + "\",";
  json += "\"pump\":" + String(pumpOn ? "true" : "false") + ",";
  json += "\"auto\":" + String(autoMode ? "true" : "false") + ",";
  json += "\"message\":\"" + message + "\"";
  json += "}";

  server.send(200, "application/json", json);
}

void handleMode() {
  if (!server.hasArg("value")) {
    server.send(400, "text/plain", "Missing mode");
    return;
  }

  String value = server.arg("value");

  if (value == "auto") {
    autoMode = true;
    message = "AUTO mode enabled.";
  }
  else if (value == "manual") {
    autoMode = false;
    message = "MANUAL mode enabled.";
  }
  else {
    server.send(400, "text/plain", "Invalid mode");
    return;
  }

  server.send(200, "text/plain", "Mode updated");
}

void handlePump() {
  if (!server.hasArg("value")) {
    server.send(400, "text/plain", "Missing pump state");
    return;
  }

  String value = server.arg("value");

  readSoilSensor();

  if (autoMode) {
    message = "Select MANUAL mode to control the pump.";
  }
  else if (moisturePercent >= STOP_WATERING) {
    setPumpState(false);
    message = "Safety cutoff: moisture reached 60%.";
  }
  else if (value == "on") {
    setPumpState(true);
    message = "Manual watering started.";
  }
  else if (value == "off") {
    setPumpState(false);
    message = "Manual watering stopped.";
  }
  else {
    server.send(400, "text/plain", "Invalid pump state");
    return;
  }

  server.send(200, "text/plain", "Pump command processed");
}

// ---------- SETUP ----------
void setup() {
  Serial.begin(115200);
  analogReadResolution(12);

  pinMode(RELAY_PIN, OUTPUT);

  // HIGH-trigger relay: LOW means OFF.
  digitalWrite(RELAY_PIN, RELAY_OFF);
  pumpOn = false;

  WiFi.mode(WIFI_AP);
  WiFi.softAP(ssid, password);

  Serial.println();
  Serial.println("ESP32 Smart Plant Watering System");
  Serial.print("Wi-Fi: ");
  Serial.println(ssid);
  Serial.print("IP Address: ");
  Serial.println(WiFi.softAPIP());

  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.on("/mode", handleMode);
  server.on("/pump", handlePump);

  server.begin();
  message = "System ready. AUTO mode enabled.";
}

// ---------- MAIN LOOP ----------
void loop() {
  server.handleClient();

  static unsigned long lastSensorRead = 0;

  if (millis() - lastSensorRead >= 500) {
    lastSensorRead = millis();

    readSoilSensor();
    updateAutomaticWatering();
  }
}
