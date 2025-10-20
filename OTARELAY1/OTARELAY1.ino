#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Update.h>
#include <DHT.h>

// ======== Konfigurasi WiFi ========
const char* ssid = "Hotspot_MeetingRoom";
const char* password = "Meeting@Tsu2025";

// ======== Pin Setup ========
#define DHTPIN 14
#define DHTTYPE DHT11
#define TRIG_PIN 26     // 🔹 Pin trigger sensor ultrasonik
#define ECHO_PIN 27     // 🔹 Pin echo sensor ultrasonik
#define RELAY_PIN 13

DHT dht(DHTPIN, DHTTYPE);

// ======== Variabel Sensor ========
float temperature = 0.0;
float humidity = 0.0;
float distanceCM = 0.0;
float thresholdTemp = 30.0; // suhu batas untuk nyalakan relay

// ======== Web Server ========
WebServer server(80);

// ======== Fungsi HTML + OTA (sama seperti sebelumnya) ========
String htmlPage() {
  String html = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>ESP32 Sensor Dashboard</title>
<style>
  body { font-family: Arial; background: #f4f6f9; text-align: center; }
  .card { display: inline-block; margin: 15px; padding: 20px; background: white; border-radius: 15px; box-shadow: 0 2px 5px rgba(0,0,0,0.2); width: 250px; }
  h1 { color: #007BFF; }
  button { padding: 10px 20px; font-size: 16px; margin-top: 10px; border: none; border-radius: 8px; cursor: pointer; }
  .on { background-color: #28a745; color: white; }
  .off { background-color: #dc3545; color: white; }
</style>
</head>
<body>
  <h1>🌡️ ESP32 Sensor Dashboard</h1>
  <div class="card">
    <h3>Temperature</h3>
    <p id="temp">-- °C</p>
  </div>
  <div class="card">
    <h3>Humidity</h3>
    <p id="hum">-- %</p>
  </div>
  <div class="card">
    <h3>Distance</h3>
    <p id="dist">-- cm</p>
  </div>
  <div class="card">
    <h3>Relay Control</h3>
    <button id="relayBtn" onclick="toggleRelay()">Toggle Relay</button>
  </div>
  <div class="card">
    <h3>OTA Firmware Update</h3>
    <a href="/updatePage"><button>Go to OTA</button></a>
  </div>

<script>
  function fetchData(){
    fetch('/data').then(res => res.json()).then(data => {
      document.getElementById('temp').innerText = data.temperature + " °C";
      document.getElementById('hum').innerText = data.humidity + " %";
      document.getElementById('dist').innerText = data.distance + " cm";
    });
  }
  function toggleRelay(){
    fetch('/toggleRelay').then(res => res.text()).then(alert);
  }
  setInterval(fetchData, 3000);
</script>
</body>
</html>
)rawliteral";
  return html;
}

String otaPage = R"rawliteral(
<!DOCTYPE html>
<html>
<head><title>OTA Update</title>
<style>
  body { font-family: Arial; text-align:center; margin-top: 50px;}
  input { margin: 10px; }
  #bar { background:#3498db; height:10px; width:0%; margin-top:20px; }
</style>
</head>
<body>
  <h2>Firmware OTA Update</h2>
  <form method="POST" enctype="multipart/form-data" id="upload_form">
    <input type="file" name="update">
    <input type="submit" value="Update">
  </form>
  <div id="bar"></div>
  <script>
    document.getElementById('upload_form').onsubmit = function(e){
      e.preventDefault();
      var form = new FormData(this);
      var xhr = new XMLHttpRequest();
      xhr.open("POST", "/update");
      xhr.upload.onprogress = function(event){
        var percent = Math.round((event.loaded / event.total) * 100);
        document.getElementById('bar').style.width = percent + '%';
      };
      xhr.onload = function(){
        alert(xhr.responseText);
        if(xhr.responseText === 'OK') location.reload();
      };
      xhr.send(form);
    };
  </script>
</body>
</html>
)rawliteral";

// ======== Setup ========
void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  dht.begin();

  // WiFi
  WiFi.begin(ssid, password);
  Serial.print("Connecting");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected!");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());

  if (MDNS.begin("esp32")) Serial.println("mDNS responder started");

  // Routes
  server.on("/", HTTP_GET, []() { server.send(200, "text/html", htmlPage()); });

  server.on("/data", HTTP_GET, []() {
    temperature = dht.readTemperature();
    humidity = dht.readHumidity();
    distanceCM = getDistance();
    String json = "{\"temperature\":" + String(temperature, 2) +
                  ",\"humidity\":" + String(humidity, 2) +
                  ",\"distance\":" + String(distanceCM, 2) + "}";
    server.send(200, "application/json", json);

    // kontrol otomatis relay
    if (temperature > thresholdTemp) digitalWrite(RELAY_PIN, HIGH);
    else digitalWrite(RELAY_PIN, LOW);
  });

  server.on("/toggleRelay", HTTP_GET, []() {
    int state = digitalRead(RELAY_PIN);
    digitalWrite(RELAY_PIN, !state);
    server.send(200, "text/plain", !state ? "Relay ON" : "Relay OFF");
  });

  // OTA
  server.on("/updatePage", HTTP_GET, []() { server.send(200, "text/html", otaPage); });
  server.on("/update", HTTP_POST, []() {
    server.send(200, "text/plain", Update.hasError() ? "FAIL" : "OK");
    ESP.restart();
  }, []() {
    HTTPUpload &upload = server.upload();
    if (upload.status == UPLOAD_FILE_START) Update.begin(UPDATE_SIZE_UNKNOWN);
    else if (upload.status == UPLOAD_FILE_WRITE) Update.write(upload.buf, upload.currentSize);
    else if (upload.status == UPLOAD_FILE_END) Update.end(true);
  });

  server.begin();
  Serial.println("HTTP server started");
}

// ======== Loop ========
void loop() {
  server.handleClient();
}

// ======== Fungsi Baca Ultrasonik ========
float getDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  long duration = pulseIn(ECHO_PIN, HIGH);
  float distance = duration * 0.034 / 2;
  return distance;
}
