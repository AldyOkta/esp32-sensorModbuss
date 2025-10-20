#include <Wire.h>                 // Library komunikasi I2C
#include <LiquidCrystal_I2C.h>    // Library untuk LCD I2C
#include <DHT.h>                  // Library untuk sensor DHT

// ==== Definisi Pin ====
#define DHTPIN 14                 // Pin data sensor DHT11
#define DHTTYPE DHT11             // Jenis sensor yang digunakan
#define RELAY 5                   // Pin relay untuk pompa / kipas

// ==== Inisialisasi Objek ====
DHT dht(DHTPIN, DHTTYPE);
LiquidCrystal_I2C lcd(0x27, 16, 2);  // Alamat I2C LCD = 0x27, ukuran 16x2

void setup() {
  Serial.begin(115200);           // Mulai komunikasi serial
  Wire.begin(21, 22);             // SDA = 21, SCL = 22 (default untuk ESP32)
  lcd.init();                     // Inisialisasi LCD
  lcd.backlight();                // Aktifkan lampu latar LCD
  dht.begin();                    // Inisialisasi sensor DHT11

  pinMode(RELAY, OUTPUT);
  digitalWrite(RELAY, HIGH);      // Relay mati di awal (aktif LOW)

  // Tampilan awal
  lcd.setCursor(0, 0);
  lcd.print("Sensor Suhu DHT11");
  lcd.setCursor(0, 1);
  lcd.print("Inisialisasi...");
  delay(1500);
  lcd.clear();
}

void loop() {
  // ==== Membaca suhu dan kelembapan ====
  float suhu = dht.readTemperature();     // Suhu dalam Celsius
  float kelembapan = dht.readHumidity();  // Kelembapan (%)

  // ==== Validasi pembacaan ====
  if (isnan(suhu) || isnan(kelembapan)) {
    Serial.println("Gagal membaca DHT11!");
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Error: DHT11");
    delay(1000);
    return;
  }

  // ==== Logika kontrol relay ====
  // Relay ON (aktif LOW) jika suhu > 30°C
  // Relay OFF jika suhu < 20°C
  if (suhu > 28) {
    digitalWrite(RELAY, LOW);   // Relay aktif (nyala)
  } 
  else digitalWrite(RELAY,HIGH);
  // ==== Tampilkan di Serial Monitor ====
  Serial.print("Suhu: ");
  Serial.print(suhu);
  Serial.print(" °C | Kelembapan: ");
  Serial.print(kelembapan);
  Serial.print(" % | Relay: ");
  Serial.println(digitalRead(RELAY) == LOW ? "ON" : "OFF");

  // ==== Tampilkan di LCD ====
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Suhu: ");
  lcd.print(suhu, 1);
  lcd.print((char)223);  // Simbol derajat
  lcd.print("C");

  lcd.setCursor(0, 1);
  if (digitalRead(RELAY) == LOW)
    lcd.print("Relay: ON  ");    // Pompa / kipas menyala
  else
    lcd.print("Relay: OFF ");    // Pompa / kipas mati

  delay(1000);  // Update tiap 1 detik
}
