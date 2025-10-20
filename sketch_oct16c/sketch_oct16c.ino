#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <DHT.h>
#include <WiFiUdp.h>
#include <NTPClient.h>

const char *ssid = "Hotspot_MeetingRoom";
const char *password = "Meeting@Tsu2025";

#define DHT_PIN 14
#define DHT_TYPE DHT11

WebServer server(80);
DHT dht(DHT_PIN, DHT_TYPE);

// Setup untuk NTP dengan offset GMT+7 (WIB)
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "id.pool.ntp.org", 25200, 60000); //25200 detik = 7 Jam , refress data dari ntp server setiap 60000 ms = 1 menit

// Struktur untuk menyimpan log data dengan timestamp
struct LogData {
  float temperature;
  float humidity;
  String timestamp;  // Simpan waktu dalam format string
};

// Array untuk menyimpan data logger
const int logSize = 16; // max data tersimpan
LogData logData[logSize];
int logIndex = 0;

// Fungsi untuk mendapatkan hari dalam bentuk string
String getDayOfWeek(int day) {
  switch (day) {
    case 0: return "Minggu";
    case 1: return "Senin";
    case 2: return "Selasa";
    case 3: return "Rabu";
    case 4: return "Kamis";
    case 5: return "Jumat";
    case 6: return "Sabtu";
    default: return "";
  }
}

void setup(void) {
  Serial.begin(115200);
  dht.begin();

  // Menghubungkan ke WiFi
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.println("");

  // Tunggu sampai terhubung
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.print("Connected to ");
  Serial.println(ssid);
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());

  // Memulai NTP
  timeClient.begin();

  // Mulai MDNS 
  if (MDNS.begin("aldy")) {
    Serial.println("MDNS responder started");
  }
  
  //handle request dari client
  server.on("/", handleRoot);
  server.on("/download", handleDownload);

  //memulai server 
  server.begin();
  Serial.println("HTTP server started");
}

void loop(void) {
  server.handleClient();

  // Memperbarui data logger dengan waktu
  logData[logIndex].temperature = readDHTTemperature();
  logData[logIndex].humidity = readDHTHumidity();
  logData[logIndex].timestamp = getFormattedTime();  // Mendapatkan timestamp dengan NTP

  logIndex = (logIndex + 1) % logSize;  // Berputar jika mencapai batas logSize

  delay(5000);  // Update setiap 5 detik
}

float readDHTTemperature() {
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
  float h = dht.readHumidity();
  if (isnan(h)) {
    Serial.println("Failed to read from DHT sensor!");
    return -1;
  } else {
    Serial.println(h);
    return h;
  }
}

// Fungsi untuk mendapatkan timestamp dalam format yang diinginkan (WIB)
String getFormattedTime() {
  timeClient.update();
  time_t rawTime = timeClient.getEpochTime(); // Mendapatkan epoch time
  struct tm *ti = localtime(&rawTime);  // Mengkonversi epoch time ke waktu lokal (WIB)

  //convert angka DoW ke nama Hari 
  String dayOfWeek = getDayOfWeek(ti->tm_wday);

  char datetime[30];
  strftime(datetime, sizeof(datetime), "%d/%m/%Y %H:%M:%S", ti);

  return dayOfWeek + ", " + String(datetime);  // FORMAT: Senin, 23/06/2025 15:24:11
}

//handle file HTML page
void handleRoot() {
  // Build table row
  String tableContent = "";
  for (int i = 0; i < logSize; i++) {
    tableContent += "<tr><td>" + String(i + 1) + "</td><td>" + String(logData[i].temperature, 2) + "&deg;C</td><td>" + String(logData[i].humidity, 2) + "%</td><td>" + logData[i].timestamp + "</td></tr>";
  }

  // HTML Template
  String html = R"rawliteral(
<html>
  <head>
    <meta http-equiv='refresh' content='5'/>
    <meta name='viewport' content='width=device-width, initial-scale=1' charset='UTF-8'>
    <link rel='stylesheet' href='https://use.fontawesome.com/releases/v5.7.2/css/all.css'
          integrity='sha384-fnmOCqbTlWIlj8LyTjo7mOUStjsKC4pOpQbqyi7RrhN7udi9RwhKkMHpvLbHG9Sr'
          crossorigin='anonymous'>
    <title>ESP32 DHT Server</title>
    <style>
      html { font-family: Arial; display: inline-block; margin: 0px auto; text-align: center; }
      h2 { font-size: 3.0rem; }
      p { font-size: 3.0rem; }
      table { width: 100%; margin-top: 20px; border-collapse: collapse; }
      th, td { padding: 10px; border: 1px solid black; }
      th { background-color: #f2f2f2; }
      tr:hover { background-color: #f5f5f5; }
      .units { font-size: 1.2rem; }
      .dht-labels { font-size: 1.5rem; vertical-align:middle; padding-bottom: 15px; }
    </style>
    <script>
      function downloadCSV() {
        var xhr = new XMLHttpRequest();
        xhr.open('GET', '/download', true);
        xhr.responseType = 'blob';
        xhr.onload = function() {
          if (xhr.status === 200) {
            var blob = new Blob([xhr.response], { type: 'text/csv' });
            var link = document.createElement('a');
            link.href = window.URL.createObjectURL(blob);
            link.download = 'data.csv';
            link.click();
          }
        };
        xhr.send();
      }
    </script>
  </head>
  <body>
    <h2>WEB-BASED Temperature & Humidity Server!</h2>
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
    <h2>Data Logger</h2>
    <button onclick='downloadCSV()'>Download CSV</button><br><br>
    <table>
      <tr><th>No</th><th>Temperature (&deg;C)</th><th>Humidity (&percnt;)</th><th>Time</th></tr>
      %TABLE%
    </table>
  </body>
</html>
)rawliteral";

  // ganti placeholder ke nilai pembacaan sensor
  html.replace("%TEMPERATURE%", String(readDHTTemperature(), 2));
  html.replace("%HUMIDITY%", String(readDHTHumidity(), 2));
  html.replace("%TABLE%", tableContent);

  // Send the HTML
  server.send(200, "text/html", html);
}


//mendownload file log dalam format CSV jika tombol donwload ditekan
void handleDownload() {
  String csvContent = "No,Temperature (°C),Humidity (%),Time\n";
  for (int i = 0; i < logSize; i++) {
    csvContent += String(i + 1) + "," + String(logData[i].temperature, 2) + "," + String(logData[i].humidity, 2) + "," + logData[i].timestamp + "\n";
  }

  server.sendHeader("Content-Disposition", "attachment; filename=data.csv");
  server.sendHeader("Content-Type", "text/csv");
  server.send(200, "text/csv", csvContent);
}