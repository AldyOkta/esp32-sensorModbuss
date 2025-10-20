#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "DHT.h"

#define DHTPIN 14        // pin data sensor DHT
#define DHTTYPE DHT11    // tipe sensor: DHT11 atau DHT22
DHT dht(DHTPIN, DHTTYPE);

// Alamat I2C LCD bisa 0x27 atau 0x3F tergantung modul kamu
LiquidCrystal_I2C lcd(0x27, 16, 2);

void setup() {
  Serial.begin(9600);
  Serial.println(F("DHT + LCD Test"));
  dht.begin();

  lcd.init();        // inisialisasi LCD
  lcd.backlight();   // nyalakan lampu belakang
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("DHT11 Monitoring");
  delay(2000);
}

void loop() {
  float h = dht.readHumidity();      // baca kelembapan
  float t = dht.readTemperature();   // baca suhu (Celsius)

  // Jika pembacaan gagal, tampilkan pesan error
  if (isnan(h) || isnan(t)) {
    Serial.println(F("Failed to read from DHT sensor!"));
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Sensor Error!");
    delay(2000);
    return;
  }

  // Tampilkan di Serial Monitor
  Serial.print(F("Humidity: "));
  Serial.print(h);
  Serial.print(F("%  Temperature: "));
  Serial.println(t);

  // Tampilkan di LCD
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Temp: ");
  lcd.print(t);
  lcd.print(" C");

  lcd.setCursor(0, 1);
  lcd.print("Hum : ");
  lcd.print(h);
  lcd.print(" %");

  delay(2000);  // baca ulang tiap 2 detik
}
