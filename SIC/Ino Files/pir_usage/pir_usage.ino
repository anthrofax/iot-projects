#define PIR_PIN 25

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  pinMode(PIR_PIN, INPUT);
  Serial.println("Mengkalibrasi....")
  delay(3000);  // Kasih waktu untuk sensor mengkalibrasi terlebih dahulu di awal
  Serial.println("PIR Program has already started.");
}

void loop() {
  // put your main code here, to run repeatedly:
  int pirMotion = digitalRead(PIR_PIN);

  if (pirMotion == HIGH) {
    unsigned long timestamp = millis();

    Serial.print("[");
    Serial.print(timestamp);
    Serial.println("s] Gerakan terdeteksi");
  } else {
    Serial.println("Tidak ada gerakan yang terdeteksi.");
  }

  delay(2000);
}
