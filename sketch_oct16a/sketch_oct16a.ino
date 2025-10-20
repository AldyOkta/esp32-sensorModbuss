/*
 * DHT11 - terhubung ke D14 3.3vdc gnd 
 * 1. sesuaikan ssid dan pasword dengan hospot atau jaringan anda 
 * 2. device akan terhubung ke hospot atau jaringan ( menjadi client) 
 * 3. buka serial monitor ( ctrl+shif +m / ctrl+shif+l)untuk melihat ip dan data temperature & humidity 
 * 4. buka web browser dan ketik ip yang sesuai dengan serial monitor 
*/

#include <WiFi.h>
#include <WiFiClient.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <DHT.h>

const char *ssid = "Hotspot_MeetingRoom";
const char *password = "Meeting@Tsu2025";

WebServer server(80);
DHT dht(14, DHT11);

void setup(void) {

  Serial.begin(115200);
  dht.begin();

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.println("");

  // Wait for connection
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.print("Connected to ");
  Serial.println(ssid);
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());

  // DNS untuk domain pengganti IP
  if (MDNS.begin("Aldy")) {
    Serial.println("MDNS responder started");
  }
  server.on("/", handleRoot);

  server.begin();
  Serial.println("HTTP server started");
}

void loop(void) {
  server.handleClient();
  delay(2);  
}


float readDHTTemperature() {
  // Sensor readings may also be up to 2 seconds
  // Read temperature as Celsius (the default)
  float t = dht.readTemperature();
  if (isnan(t)) {
    Serial.println("Failed to read from DHT sensor!");
    return -1;
  } else {
    Serial.println(t);
    return t;
  }
}

float readDHTHumidity() {
  // Sensor readings may also be up to 2 seconds
  float h = dht.readHumidity();
  if (isnan(h)) {
    Serial.println("Failed to read from DHT sensor!");
    return -1;
  } else {
    Serial.println(h);
    return h;
  }
}

void handleRoot() {
  String html_page = R"rawliteral(
<html>
  <head>
    <meta http-equiv='refresh' content='4'/>
    <meta name='viewport' content='width=device-width, initial-scale=1'>
    <link rel='stylesheet' href='https://use.fontawesome.com/releases/v5.7.2/css/all.css' 
          integrity='sha384-fnmOCqbTlWIlj8LyTjo7mOUStjsKC4pOpQbqyi7RrhN7udi9RwhKkMHpvLbHG9Sr' 
          crossorigin='anonymous'>
    <title>ESP32 DHT Server</title>
    <style>
      html { font-family: Arial; display: inline-block; margin: 0px auto; text-align: center;}
      h2 { font-size: 3.0rem; }
      p { font-size: 3.0rem; }
      .units { font-size: 1.2rem; }
      .dht-labels { font-size: 1.5rem; vertical-align:middle; padding-bottom: 15px;}
    </style>
  </head>
  <body>
    <h2>Local Web-Base ESP32 Temperature & Humidity!</h2>
    <p>
      <i class='fas fa-thermometer-half' style='color:#ca3517;'></i>
      <span class='dht-labels'>Temperature</span>
      <span>%TEMPERATURE%</span>
      <sup class='units'>&deg;C</sup>
    </p>
    <p>
      <i class='fas fa-tint' style='color:#00add6;'></i>
      <span class='dht-labels'>Humidity</span>
      <span>%HUMIDITY%</span>
      <sup class='units'>&percnt;</sup>
    </p>
  </body>
</html>
)rawliteral";

  html_page.replace("%TEMPERATURE%", String(readDHTTemperature(), 2));
  html_page.replace("%HUMIDITY%", String(readDHTHumidity(), 2));

  server.send(200, "text/html", html_page);
}