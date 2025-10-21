#include <WiFi.h>
#include <ModbusIP_ESP8266.h>
#include "DHT.h"

// ==========================
// KONFIGURASI PIN
// ==========================
#define TOUCH_PIN 4      // Sensor sentuh (T0)
#define RELAY_PIN 5      // Relay 1
#define DHTPIN 14        // Sensor DHT11
#define DHTTYPE DHT11

// ==========================
// ALAMAT MODBUS
// ==========================
#define TEMPERATURE_ADDRESS 100
#define HUMIDITY_ADDRESS    101
#define RELAY_ADDRESS       102  // Coil untuk relay

// ==========================
// KONFIGURASI WIFI
// ==========================
const char* ssid = "Hotspot_MeetingRoom";
const char* pass = "Meeting@Tsu2025";

// Alamat IP statis (opsional)
IPAddress local_IP(192, 168, 100, 149);
IPAddress gateway(192, 168, 100, 1);
IPAddress subnet(255, 255, 255, 0);

// ==========================
// OBJEK SENSOR & MODBUS
// ==========================
DHT dht(DHTPIN, DHTTYPE);
ModbusIP mb;

// ==========================
// VARIABEL GLOBAL
// ==========================
int touchValue = 0;
int threshold = 30;          // Nilai ambang sentuh
bool relayState = false;     // Status relay
unsigned long lastDHTRead = 0;

void setup() {
  Serial.begin(115200);
  Serial.println(F("MODBUS TCP OVER WIFI ESP32 + Touch + DHT11 + Relay"));

  // =======================
  // WiFi Setup
  // =======================
  WiFi.begin(ssid, pass);
  Serial.print("Menghubungkan ke WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.println("WiFi Terhubung!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  // =======================
  // Setup pin & sensor
  // =======================
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW); // Relay OFF default
  dht.begin();

  // =======================
  // Setup Modbus
  // =======================
  mb.server();
  mb.addHreg(TEMPERATURE_ADDRESS);
  mb.addHreg(HUMIDITY_ADDRESS);
  mb.addCoil(RELAY_ADDRESS);
}

void loop() {
  // Jalankan tugas Modbus
  mb.task();

  // =======================
  // Baca Sensor Sentuh
  // =======================
  touchValue = touchRead(TOUCH_PIN);
  if (touchValue < threshold) {
    relayState = !relayState;  // Toggle relay
    digitalWrite(RELAY_PIN, relayState ? LOW : HIGH);
    mb.Coil(RELAY_ADDRESS, relayState);  // Sinkron ke Modbus
    Serial.print("Relay dari TOUCH: ");
    Serial.println(relayState ? "ON" : "OFF");
    delay(500); // debounce
  }

  // =======================
  // Kontrol dari Modbus Coil
  // =======================
  bool coilState = mb.Coil(RELAY_ADDRESS);
  if (coilState != relayState) {
    relayState = coilState;
    digitalWrite(RELAY_PIN, relayState ? HIGH : LOW);
    Serial.print("Relay dari MODBUS: ");
    Serial.println(relayState ? "ON" : "OFF");
  }

  // =======================
  // Baca Sensor DHT11 tiap 2 detik
  // =======================
  if (millis() - lastDHTRead >= 2000) {
    lastDHTRead = millis();

    float humidity = dht.readHumidity();
    float temperature = dht.readTemperature();

    if (isnan(humidity) || isnan(temperature)) {
      Serial.println("Gagal membaca dari DHT11!");
    } else {
      Serial.print("Suhu: ");
      Serial.print(temperature);
      Serial.print(" °C | Kelembapan: ");
      Serial.print(humidity);
      Serial.println(" %");

      // Simpan ke Modbus Holding Register (dikali 10 agar integer)
      mb.Hreg(TEMPERATURE_ADDRESS, temperature * 10);
      mb.Hreg(HUMIDITY_ADDRESS, humidity * 10);
    }
  }

  delay(100);
}