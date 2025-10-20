#include <WiFi.h>
#include "ThingSpeak.h"
#include "DHT.h"
#include <OneWire.h>
#include <DallasTemperature.h>

// ==================== PIN SETUP ====================
#define DHTPIN 26
#define DHTTYPE DHT11
#define TRIG_PIN 27
#define ECHO_PIN 32
#define RELAY1_PIN 16
#define RELAY2_PIN 17
#define ONE_WIRE_BUS 4   // DS18B20 di GPIO4

// ==================== OBJEK DAN VARIABEL ====================
DHT dht(DHTPIN, DHTTYPE);
WiFiClient client;
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

const char* ssid = "Hotspot_MeetingRoom";
const char* pass = "Meeting@Tsu2025";

unsigned long myChannelNumber = 3121263;
const char *myWriteAPIKey = "WMOK0KBWCK36GACL";

const float GAMMA = 0.7;
const float RL10 = 50;

unsigned long lastTime = 0;
unsigned long timerDelay = 3000; // kirim setiap 30 detik

// ==================== SETUP ====================
void setup() {
  Serial.begin(9600);
  dht.begin();
  sensors.begin();

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(RELAY1_PIN, OUTPUT);
  pinMode(RELAY2_PIN, OUTPUT);

  digitalWrite(RELAY1_PIN, LOW);
  digitalWrite(RELAY2_PIN, LOW);

  WiFi.mode(WIFI_STA);
  connectToWiFi();

  ThingSpeak.begin(client);

  Serial.println("=== Sistem Sensor & IoT Siap ===");
}

// ==================== LOOP ====================
void loop() {
  if ((millis() - lastTime) > timerDelay) {
    if (WiFi.status() != WL_CONNECTED) {
      connectToWiFi();
    }

    // === Sensor DHT (udara) ===
    float temperature = dht.readTemperature();
    float humidity = dht.readHumidity();

       // === Sensor Ultrasonik (HC-SR04) ===
    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(2);
    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);
    long duration = pulseIn(ECHO_PIN, HIGH);
    float distance = duration * 0.0343 / 2; // cm

    // === Sensor DS18B20 (suhu air) ===
    sensors.requestTemperatures();
    float waterTemp = sensors.getTempCByIndex(0);

    // === Logika Relay 1: Pompa Air ===
    if (distance > 25.0) { // Tangki kosong
      digitalWrite(RELAY1_PIN, HIGH);
      Serial.println("Pompa ON - Tangki kosong");
    } else if (distance < 10.0) { // Tangki penuh
      digitalWrite(RELAY1_PIN, LOW);
      Serial.println("Pompa OFF - Tangki penuh");
    }

      // === Logika Relay 2: Berdasarkan Suhu Air (DS18B20) ===
    if (waterTemp < 24.0) { // suhu air dingin → hidupkan relay
      digitalWrite(RELAY2_PIN, HIGH);
      Serial.println("Relay2 ON - Suhu air rendah");
    } else { // suhu air >= 24 → matikan relay
      digitalWrite(RELAY2_PIN, LOW);
      Serial.println("Relay2 OFF - Suhu air tinggi");
    }

    // === Output ke Serial Monitor ===
    Serial.println("=========================");
    Serial.println("Temp Udara : " + String(temperature, 1) + " °C");
    Serial.println("Kelembapan : " + String(humidity, 1) + " %");
    Serial.println("Jarak Air  : " + String(distance, 1) + " cm");
    Serial.println("Suhu Air   : " + String(waterTemp, 1) + " °C");
    Serial.println("=========================\n");

    // === Kirim Data ke ThingSpeak ===
    ThingSpeak.setField(1, temperature); // suhu udara
    ThingSpeak.setField(2, humidity);    // kelembapan
    ThingSpeak.setField(3, waterTemp);   // suhu air
    ThingSpeak.setField(4, distance);    // jarak ultrasonik

    int responseCode = ThingSpeak.writeFields(myChannelNumber, myWriteAPIKey);
    if (responseCode == 200) {
      Serial.println("✅ Channel update successful.");
    }

    lastTime = millis();
  }
}

// ==================== KONEKSI WIFI ====================
void connectToWiFi() {
  Serial.print("Connecting to WiFi");
  WiFi.begin(ssid, pass);
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(1000);
  }
  Serial.println("\n✅ Connected to WiFi!");
}
