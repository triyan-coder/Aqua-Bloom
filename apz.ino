#include <WiFi.h>
#include <WebServer.h>

#define rl 23
#define s2 33
#define s 32

const char* ssid = "Auto_Planting_System";
const char* password = "plant1234";

WebServer server(80);

// SOIL CALIBRATION (check serial monitor and change)
int soilDry = 4095;    // reading in dry soil
int soilWet = 1500;    // reading in wet soil
int startBelow = 35;   // pump starts below this moisture %

// WATER SENSOR: set to about half of the "Water:" value when dipped
int waterLimit = 2000;

int val = 0;
int val2 = 0;
int moisture = 0;

bool pumpStatus = false;
bool soaking = false;
bool waterLow = true;

unsigned long pumpTimer = 0;
unsigned long readTimer = 0;

const char webpage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>

<meta name="viewport" content="width=device-width, initial-scale=1">

<title>Aqua Bloom</title>

<style>

* {
  box-sizing: border-box;
}

body {
  margin: 0;
  background: #080808;
  color: #FFFFFF;
  font-family: Arial, sans-serif;
}

header {
  background: #111111;
  text-align: center;
  padding: 25px 10px;
  border-bottom: 2px solid #D4AF37;
}

header h1 {
  color: #D4AF37;
  font-size: 26px;
  letter-spacing: 1px;
}

header p {
  color: #FFFFFF;
  letter-spacing: 2px;
  font-size: 12px;
}

.container {
  max-width: 500px;
  padding: 18px;
  margin: auto;
}

.card {
  background: #171717;
  border: 1px solid #806B2A;
  border-radius: 18px;
  padding: 22px;
  margin-bottom: 18px;
  box-shadow: 0 0 12px #D4AF3715;
}

.title {
  color: #D4AF37;
  font-size: 16px;
  font-weight: bold;
}

.battery {
  height: 55px;
  width: 100%;
  border: 3px solid #D4AF37;
  border-radius: 10px;
  padding: 4px;
  margin-top: 25px;
  position: relative;
}

.battery:after {
  content: "";
  position: absolute;
  right: -10px;
  top: 15px;
  height: 20px;
  width: 7px;
  background: #D4AF37;
}

.fill {
  height: 100%;
  width: 0%;
  background: linear-gradient(
    90deg,
    #D4AF37,
    #F5D76E
  );
  border-radius: 5px;
  transition: width .5s;
  box-shadow: 0 0 12px #D4AF37;
}

.percent {
  color: #D4AF37;
  text-align: center;
  font-size: 36px;
  font-weight: bold;
  margin-top: 18px;
}

.status {
  text-align: center;
  padding: 17px;
  margin-top: 15px;
  border-radius: 12px;
  font-size: 21px;
  font-weight: bold;
}

.on, .available {
  color: #F5D76E;
  background: #302810;
  border: 1px solid #D4AF37;
  box-shadow: 0 0 12px #D4AF3720;
}

.off {
  color: #FFFFFF;
  background: #222222;
  border: 1px solid #555555;
}

.low {
  color: #D4AF37;
  background: #302810;
  border: 1px solid #D4AF37;
  box-shadow: 0 0 12px #D4AF3730;
}

.value {
  color: #D4AF37;
  font-size: 30px;
  margin-top: 12px;
}

.footer {
  text-align: center;
  color: #FFFFFF;
  padding: 20px;
  font-size: 12px;
  letter-spacing: 1px;
}

</style>
</head>

<body>

<header>

<h1>AQUA BLOOM</h1>

<p>SMART IRRIGATION DASHBOARD</p>

</header>

<div class="container">

<!-- SOIL MOISTURE -->

<div class="card">

<div class="title">
SOIL MOISTURE LEVEL
</div>

<div class="battery">

<div class="fill" id="batteryFill"></div>

</div>

<div class="percent">

<span id="moisture">0</span>%

</div>

<p style="text-align:center;color:#FFFFFF">
Soil Moisture Detection
</p>

</div>


<!-- PUMP STATUS -->

<div class="card">

<div class="title">
WATER PUMP STATUS
</div>

<div id="pump" class="status off">

PUMP OFF

</div>

</div>


<!-- WATER LEVEL -->

<div class="card">

<div class="title">
WATER LEVEL SENSOR
</div>

<div id="water" class="status low">

WATER UNAVAILABLE

</div>

<div class="value">

<span id="waterSensor">0</span>

</div>

<p style="color:#FFFFFF">
ESP32 GPIO 33
</p>

</div>


<!-- SOIL SENSOR -->

<div class="card">

<div class="title">
SOIL SENSOR VALUE
</div>

<div class="value">

<span id="sensor">0</span>

</div>

<p style="color:#FFFFFF">
ESP32 GPIO 32
</p>

</div>


<!-- SYSTEM STATUS -->

<div class="card">

<div class="title">
SYSTEM STATUS
</div>

<div class="value"
style="font-size:19px"
id="system">

Please Refill Tank

</div>

</div>

</div>


<div class="footer">

AQUA BLOOM

<br><br>

Develope by Ts

</div>


<script>

function updateData() {

fetch('/data')

.then(response => {

if (!response.ok) {
  throw new Error("Server error");
}

return response.json();

})

.then(data => {

document.getElementById("sensor").innerText =
data.sensor;

document.getElementById("waterSensor").innerText =
data.waterSensor;

document.getElementById("moisture").innerText =
data.moisture;

document.getElementById("batteryFill").style.width =
data.moisture + "%";


let pump = document.getElementById("pump");

let water = document.getElementById("water");

let system = document.getElementById("system");


if(data.waterLow == 1) {

water.innerText = "WATER UNAVAILABLE";

water.className = "status low";

system.innerText = "Please Refill Tank";

}

else {

water.innerText = "WATER AVAILABLE";

water.className = "status available";

system.innerText = "System Monitoring";

}


if(data.pump == 1) {

pump.innerText = "PUMP ON";

pump.className = "status on";

system.innerText = "Watering In Progress";

}

else if(data.soaking == 1) {

pump.innerText = "SOAKING";

pump.className = "status off";

if(data.waterLow == 0) {

system.innerText = "Waiting For Water To Soak";

}

}

else {

pump.innerText = "PUMP OFF";

pump.className = "status off";

}

})

.catch(error => {

document.getElementById("system").innerText =
"Connection Error";

});

}


setInterval(updateData, 500);

updateData();

</script>

</body>
</html>
)rawliteral";


// AVERAGE READING TO STOP JUMPING VALUES
int readAvg(int pin) {

  long total = 0;

  for (int i = 0; i < 20; i++) {
    total += analogRead(pin);
    delay(2);
  }

  return total / 20;
}


void readSensors() {

  val = readAvg(s);

  // water sensor: near 0 when dry, rises in water
  val2 = readAvg(s2);

  if (val2 < 200) val2 = 0;

  waterLow = (val2 < waterLimit);

  moisture = map(val, soilDry, soilWet, 0, 100);
  moisture = constrain(moisture, 0, 100);

  Serial.print("Soil: ");
  Serial.print(val);
  Serial.print(" | Moisture: ");
  Serial.print(moisture);
  Serial.print("% | Water: ");
  Serial.print(val2);
  Serial.print(" | Pump: ");
  Serial.println(pumpStatus ? "ON" : "OFF");
}


// 5 SEC PUMP, THEN 10 SEC SOAK
void controlPump() {

  unsigned long now = millis();

  if (pumpStatus && (waterLow || now - pumpTimer >= 5000)) {
    pumpStatus = false;
    soaking = true;
    pumpTimer = now;
  }
  else if (soaking && now - pumpTimer >= 10000) {
    soaking = false;
  }
  else if (!pumpStatus && !soaking && !waterLow && moisture < startBelow) {
    pumpStatus = true;
    pumpTimer = now;
  }

  digitalWrite(rl, pumpStatus ? HIGH : LOW);
}


void setup() {

  Serial.begin(9600);

  pinMode(rl, OUTPUT);
  pinMode(s, INPUT);
  pinMode(s2, INPUT);

  digitalWrite(rl, LOW);

  readSensors();

  WiFi.softAP(ssid, password);

  Serial.println("WiFi Started");
  Serial.print("IP Address: ");
  Serial.println(WiFi.softAPIP());


  server.on("/", []() {

    server.send_P(200, "text/html", webpage);

  });


  server.on("/data", []() {

    String json = "{";

    json += "\"sensor\":" + String(val) + ",";
    json += "\"waterSensor\":" + String(val2) + ",";
    json += "\"moisture\":" + String(moisture) + ",";
    json += "\"waterLow\":" + String(waterLow ? 1 : 0) + ",";
    json += "\"pump\":" + String(pumpStatus ? 1 : 0) + ",";
    json += "\"soaking\":" + String(soaking ? 1 : 0);

    json += "}";

    server.send(200, "application/json", json);

  });


  server.begin();

  Serial.println("Web Server Started");

}


void loop() {

  server.handleClient();

  if (millis() - readTimer >= 200) {
    readTimer = millis();
    readSensors();
  }

  controlPump();

}
