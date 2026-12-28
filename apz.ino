
#include <WiFi.h>
#include <WebServer.h>

#define rl 23
#define s2 33
#define s 32

const char* ssid = "Auto_Planting_System";
const char* password = "plant1234";

WebServer server(80);

int t = 3900;
int val = 0;
int val2 = 0;
int moisture = 0;

bool pumpStatus = false;
bool waterLow = false;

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

<div id="water" class="status available">

CHECKING...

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

Monitoring...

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

water.innerText = "WATER LEVEL LOW";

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

if(data.waterLow == 0) {

system.innerText = "Watering In Progress";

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


setInterval(updateData, 1000);

updateData();

</script>

</body>
</html>
)rawliteral";


void setup() {

  Serial.begin(9600);

  pinMode(rl, OUTPUT);
  pinMode(s, INPUT);
  pinMode(s2, INPUT);

  digitalWrite(rl, LOW);

  WiFi.softAP(ssid, password);

  Serial.println("WiFi Started");

  Serial.print("IP Address: ");

  Serial.println(WiFi.softAPIP());


  server.on("/", []() {

    server.send_P(
      200,
      "text/html",
      webpage
    );

  });


  server.on("/data", []() {

    val = analogRead(s);

    val2 = analogRead(s2);


    // CHECK WATER LEVEL

    waterLow = (val2 < 2000);


    // PUMP CONTROL

    if(waterLow) {

      pumpStatus = false;

    }

    else if(val > t) {

      pumpStatus = true;

    }

    else {

      pumpStatus = false;

    }


    digitalWrite(
      rl,
      pumpStatus ? HIGH : LOW
    );


    // SOIL MOISTURE PERCENTAGE

    moisture = map(
      val,
      4095,
      0,
      0,
      100
    );

    moisture = constrain(
      moisture,
      0,
      100
    );


    // JSON DATA

    String json = "{";

    json += "\"sensor\":" + String(val) + ",";

    json += "\"waterSensor\":" + String(val2) + ",";

    json += "\"moisture\":" + String(moisture) + ",";

    json += "\"waterLow\":" +
            String(waterLow ? 1 : 0) + ",";

    json += "\"pump\":" +
            String(pumpStatus ? 1 : 0);

    json += "}";


    server.send(
      200,
      "application/json",
      json
    );


    // SERIAL MONITOR

    Serial.print("Soil: ");

    Serial.print(val);

    Serial.print(" | Water: ");

    Serial.print(val2);

    Serial.print(" | Pump: ");

    Serial.println(
      pumpStatus ? "ON" : "OFF"
    );

  });


  server.begin();

  Serial.println("Web Server Started");

}


void loop() {

  server.handleClient();

}
