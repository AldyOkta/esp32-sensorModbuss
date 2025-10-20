#define lampu1 26          // Lampu pertama
#define lampu2 25          // Lampu kedua

#define touchOn T0         // GPIO4 → untuk ON
#define touchOff T2        // GPIO2 → untuk OFF

int threshold = 30;        // ambang batas sentuh (atur sesuai kondisi)
bool lampuNyala = false;   // status global: lampu hidup/mati

void setup() {
  Serial.begin(115200);
  Serial.println("ESP32 Touch Sensor - Dua Lampu ON/OFF");

  pinMode(lampu1, OUTPUT);
  pinMode(lampu2, OUTPUT);

  // pastikan semua lampu mati saat awal
  digitalWrite(lampu1, HIGH);
  digitalWrite(lampu2, HIGH);

  Serial.println("Kondisi awal: Lampu OFF");
}

void loop() {
  int nilaiTouchOn = touchRead(touchOn);     // baca sensor T0
  int nilaiTouchOff = touchRead(touchOff);   // baca sensor T2

  // tampilkan hasil pembacaan di Serial Monitor
  Serial.print("Touch ON (T0): ");
  Serial.print(nilaiTouchOn);
  Serial.print("\tTouch OFF (T2): ");
  Serial.println(nilaiTouchOff);

  // jika disentuh T0 → nyalakan lampu
  if (nilaiTouchOn < threshold) {
    lampuNyala = true;
    Serial.println("Lampu: ON");
    delay(200); // anti-bounce
  }

  // jika disentuh T2 → matikan lampu
  if (nilaiTouchOff < threshold) {
    lampuNyala = false;
    Serial.println("Lampu: OFF");
    delay(200);
  }

  // kontrol status lampu
  if (lampuNyala) { 
    digitalWrite(lampu1, LOW);
    digitalWrite(lampu2, LOW);
  } else {
    digitalWrite(lampu1, HIGH);
    digitalWrite(lampu2, HIGH);
  }

  delay(50); // jeda kecil untuk kestabilan pembacaan
}
