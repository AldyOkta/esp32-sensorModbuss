#include <WiFi.h>
#include <WiFiClient.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Update.h>
#include <DHT.h>
#include <NTPClient.h>
#include <WiFiUdp.h>

// ==================== Konfigurasi WiFi ====================
const char* ssid = "Hotspot_MeetingRoom";
const char* password = "Meeting@Tsu2025";

// ==================== Konfigurasi Relay ====================
const int Relay1 = 13; // Relay 1 (Manual + Otomatis suhu)
const int Relay2 = 5;  // Relay 2 (Pompa Air otomatis)
int relayState1 = HIGH; // HIGH = OFF (active-LOW)
int relayState2 = HIGH; // HIGH = OFF (active-LOW)

// ==================== Sensor DHT11 ====================
#define DHTPIN 14
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);
float temperature = 0.0;
float humidity = 0.0;

// ==================== Sensor Ultrasonik ====================
#define PIN_TRIG 26
#define PIN_ECHO 27
#define MAX_DISTANCE 20
#define MIN_DISTANCE 0
float waterLevelPercent = 0.0;
int distanceCM = 0;

// ==================== Web Server & NTP ====================
WebServer server(80);
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "id.pool.ntp.org", 25200, 60000);

String dataLog = "Timestamp,Temperature,Humidity,WaterLevel\n";

// ==================== Fungsi Baca Sensor ====================
void readDistanceSensor() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  long duration = pulseIn(PIN_ECHO, HIGH, 30000);
  distanceCM = duration / 58;
  if (distanceCM > MAX_DISTANCE) distanceCM = MAX_DISTANCE;
  if (distanceCM < MIN_DISTANCE) distanceCM = MIN_DISTANCE;

  waterLevelPercent = (1.0 - (float)distanceCM / MAX_DISTANCE) * 100.0;
  waterLevelPercent = constrain(waterLevelPercent, 0, 100);

  // Pompa otomatis
  if (waterLevelPercent >= 80) {
    digitalWrite(Relay2, HIGH); // Matikan
    relayState2 = HIGH;
  } else if (waterLevelPercent <= 20) {
    digitalWrite(Relay2, LOW); // Nyalakan
    relayState2 = LOW;
  }
}

// ==================== Halaman Login ====================
String login_page = R"rawliteral(
<!DOCTYPE html>
<html>
<head><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'>
<title>ESP32 Login</title></head>
<body>
  <form onsubmit="return check(this)">
    <h2>ESP32 Login</h2>
    <input name="userid" placeholder="User ID">
    <input name="pwd" type="password" placeholder="Password">
    <input type="submit" class="btn" value="Login">
  </form>
  <script>
    function check(form){
      if(form.userid.value==='admin' && form.pwd.value==='admin'){
        window.location.href='/control';
        return false;
      } else {
        alert('Invalid Username or Password');
        return false;
      }
    }
  </script>
</body>
</html>
)rawliteral";

// ==================== Halaman Control ====================
String controlPage() {
  bool relay1On = (digitalRead(Relay1) == LOW);
  bool relay2On = (digitalRead(Relay2) == LOW);

  String relay1Class = relay1On ? "btn-success" : "btn-danger";
  String relay1Text  = relay1On ? "ON" : "OFF";
  String relay2Class = relay2On ? "btn-success" : "btn-danger";
  String relay2Text  = relay2On ? "ON" : "OFF";

  String html = "";
  html += "<!DOCTYPE html><html lang='en'><head><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'><title>ESP32 Dashboard</title>";
  html += "<link rel='stylesheet' href='https://cdn.jsdelivr.net/npm/bootstrap@5.3.0-alpha3/dist/css/bootstrap.min.css'>";
  html += "<link rel='stylesheet' href='https://cdnjs.cloudflare.com/ajax/libs/font-awesome/6.0.0/css/all.min.css'>";
  html += "<style>body{background:#f4f6f9;font-family:Arial;} .card{border-radius:12px}</style></head><body>";
  html += "<div class='container py-5'><h1 class='text-center text-primary mb-4'><i class='fas fa-microchip'></i> ESP32 Dashboard</h1>";

  // Buttons
  html += "<div class='row text-center mb-4'><div class='col-md-6'><h3>Relay 1 (Suhu > 28°C otomatis)</h3>";
  html += "<button id='relayBtn1' class='btn btn-lg " + relay1Class + "' onclick='toggleRelay(1)'><i class='fas fa-toggle-on'></i> Relay 1: " + relay1Text + "</button></div>";
  html += "<div class='col-md-6'><h3>Relay 2 (Pompa Otomatis)</h3>";
  html += "<button id='relayBtn2' class='btn btn-lg " + relay2Class + "' disabled><i class='fas fa-faucet-drip'></i> Pompa: " + relay2Text + "</button>";
  html += "<p class='text-muted mt-2'>(Otomatis: Level 20–80%)</p></div></div>";

  html += "<div class='row'><div class='col-md-4'><div class='card p-4 text-center shadow-sm'><h3>Temp</h3><p id='temperature' class='display-6'>-- °C</p></div></div>";
  html += "<div class='col-md-4'><div class='card p-4 text-center shadow-sm'><h3>Humidity</h3><p id='humidity' class='display-6'>-- %</p></div></div>";
  html += "<div class='col-md-4'><div class='card p-4 text-center shadow-sm'><h3>Level Air</h3><p id='waterLevel' class='display-6'>-- %</p><p class='text-muted'>Jarak: <span id='distanceCM'>--</span> cm</p></div></div></div>";

  html += "<div class='text-center mt-4'><a href='/serverIndex' class='btn btn-warning btn-lg'><i class='fas fa-upload'></i> Firmware Update</a> ";
  html += "<a href='/downloadLog' class='btn btn-secondary btn-lg'><i class='fas fa-file-download'></i> Download CSV</a></div>";
  html += "<canvas id='chart' height='120' style='margin-top:20px;'></canvas>";
  html += "<table class='table table-striped mt-4'><thead><tr><th>Timestamp</th><th>Temp (°C)</th><th>Hum (%)</th><th>Level (%)</th></tr></thead><tbody id='dataLogTable'></tbody></table>";

  html += "<script src='https://cdn.jsdelivr.net/npm/chart.js'></script><script>";
  html += "let ctx=document.getElementById('chart').getContext('2d');";
  html += "let chart=new Chart(ctx,{type:'line',data:{labels:[],datasets:[{label:'Temp (°C)',data:[],borderColor:'red',fill:false},{label:'Humidity (%)',data:[],borderColor:'blue',fill:false},{label:'Level (%)',data:[],borderColor:'green',fill:false}]},options:{responsive:true,scales:{y:{beginAtZero:true,max:100}}}});";
  html += "function toggleRelay(id){fetch('/toggleRelay?id='+id).then(r=>r.json()).then(j=>{updateRelayButton(1,j.state);});}";
  html += "function updateRelayButton(id,state){let btn=document.getElementById('relayBtn'+id);if(!btn)return;if(state==='ON'){btn.classList.remove('btn-danger');btn.classList.add('btn-success');btn.innerHTML='<i class=\"fas fa-toggle-on\"></i> Relay 1: ON';}else{btn.classList.remove('btn-success');btn.classList.add('btn-danger');btn.innerHTML='<i class=\"fas fa-toggle-on\"></i> Relay 1: OFF';}}";
  html += "function updateSensors(){fetch('/sensorData').then(r=>r.json()).then(data=>{document.getElementById('temperature').textContent=data.temperature+' °C';document.getElementById('humidity').textContent=data.humidity+' %';document.getElementById('waterLevel').textContent=data.waterLevel+' %';document.getElementById('distanceCM').textContent=data.distanceCM;";
  html += "if(data.relay1==='ON')updateRelayButton(1,'ON');else updateRelayButton(1,'OFF');";
  html += "let b2=document.getElementById('relayBtn2');if(data.relay2==='ON'){b2.classList.remove('btn-danger');b2.classList.add('btn-success');b2.innerHTML='<i class=\"fas fa-faucet-drip\"></i> Pompa: ON';}else{b2.classList.remove('btn-success');b2.classList.add('btn-danger');b2.innerHTML='<i class=\"fas fa-faucet-drip\"></i> Pompa: OFF';}";
  html += "chart.data.labels.push(data.timestamp);chart.data.datasets[0].data.push(data.temperature);chart.data.datasets[1].data.push(data.humidity);chart.data.datasets[2].data.push(data.waterLevel);if(chart.data.labels.length>12){chart.data.labels.shift();chart.data.datasets.forEach(ds=>ds.data.shift());}chart.update();";
  html += "let row=<tr><td>${data.timestamp}</td><td>${data.temperature}</td><td>${data.humidity}</td><td>${data.waterLevel}</td></tr>;let table=document.getElementById('dataLogTable');table.innerHTML=row+table.innerHTML;});}";
  html += "setInterval(updateSensors,5000);updateSensors();</script>";
  html += "</div></body></html>";
  return html;
}

// ==================== OTA ====================
String main_page = R"rawliteral(
<!DOCTYPE html>
<html><head><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'><title>ESP32 OTA</title></head>
<body style='font-family:Arial;text-align:center;margin-top:40px'>
<h2>ESP32 OTA Firmware Update</h2>
<form method='POST' action='#' enctype='multipart/form-data' id='upload_form'>
  <input type='file' name='update' id='file'><br><br>
  <input type='submit' value='Upload & Update'>
</form>
<script>
document.getElementById('upload_form').onsubmit=function(e){
  e.preventDefault();
  var fd=new FormData(this);
  fetch('/update',{method:'POST',body:fd}).then(r=>r.text()).then(t=>console.log(t));
};
</script>
</body></html>
)rawliteral";

// ==================== SETUP ====================
void setup() {
  Serial.begin(115200);
  pinMode(Relay1, OUTPUT);
  pinMode(Relay2, OUTPUT);
  digitalWrite(Relay1, relayState1);
  digitalWrite(Relay2, relayState2);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  dht.begin();

  WiFi.begin(ssid, password);
  WiFi.mode(WIFI_STA);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println("\nConnected: " + WiFi.localIP().toString());
  if (MDNS.begin("esp32")) Serial.println("mDNS responder started");
  timeClient.begin();

  // Routes
  server.on("/", [](){ server.send(200,"text/html", login_page); });
  server.on("/control", [](){ server.send(200,"text/html", controlPage()); });
  server.on("/serverIndex", [](){ server.send(200,"text/html", main_page); });

  server.on("/toggleRelay", [](){
    if (server.hasArg("id") && server.arg("id") == "1") {
      int cur = digitalRead(Relay1);
      int next = (cur == LOW) ? HIGH : LOW;
      digitalWrite(Relay1, next);
      relayState1 = next;
      String stateText = (next == LOW) ? "ON" : "OFF";
      String resp = "{\"state\":\"" + stateText + "\"}";
      server.send(200, "application/json", resp);
    } else {
      server.send(400, "text/plain", "Invalid relay ID");
    }
  });

  server.on("/sensorData", [](){
    timeClient.update();
    temperature = dht.readTemperature();
    humidity = dht.readHumidity();
    readDistanceSensor();
    String timeStamp = timeClient.getFormattedTime();
    dataLog += timeStamp + "," + String(temperature) + "," + String(humidity) + "," + String(waterLevelPercent) + "\n";

    bool r1On = (digitalRead(Relay1) == LOW);
    bool r2On = (digitalRead(Relay2) == LOW);

    String json = "{";
    json += "\"timestamp\":\"" + timeStamp + "\"";
    json += ",\"temperature\":" + String(temperature,1);
    json += ",\"humidity\":" + String(humidity,1);
    json += ",\"waterLevel\":" + String(waterLevelPercent,1);
    json += ",\"distanceCM\":" + String(distanceCM);
    json += ",\"relay1\":\"" + String(r1On ? "ON" : "OFF") + "\"";
    json += ",\"relay2\":\"" + String(r2On ? "ON" : "OFF") + "\"";
    json += "}";
    server.send(200, "application/json", json);
  });

  server.on("/downloadLog", [](){ server.send(200, "text/csv", dataLog); });

  server.on("/update", HTTP_POST, [](){
    server.send(200, "text/plain", Update.hasError() ? "FAIL" : "OK");
    ESP.restart();
  }, [](){
    HTTPUpload& upload = server.upload();
    if (upload.status == UPLOAD_FILE_START) Update.begin(UPDATE_SIZE_UNKNOWN);
    else if (upload.status == UPLOAD_FILE_WRITE) Update.write(upload.buf, upload.currentSize);
    else if (upload.status == UPLOAD_FILE_END) Update.end(true);
  });

  server.begin();
  Serial.println("HTTP server started");
}

// ==================== LOOP ====================
void loop() {
  server.handleClient();

  // === AUTO RELAY 1: ON jika suhu > 28°C, OFF jika <= 28°C ===
  static unsigned long lastCheck = 0;
  if (millis() - lastCheck >= 3000) { // cek tiap 3 detik
    lastCheck = millis();
    float t = dht.readTemperature();
    if (!isnan(t)) {
      if (t > 28 && digitalRead(Relay1) == HIGH) {
        digitalWrite(Relay1, LOW);  // ON
        relayState1 = LOW;
        Serial.println("Relay 1 AUTO ON (temp > 28)");
      } else if (t <= 28 && digitalRead(Relay1) == LOW) {
        digitalWrite(Relay1, HIGH); // OFF
        relayState1 = HIGH;
        Serial.println("Relay 1 AUTO OFF (temp <= 28)");
      }
    }
  }
}