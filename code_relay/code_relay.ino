// --- Konfigurasi pin ---
#define RELAY_PIN  23   // pin GPIO23 terhubung ke input relay
#define UNLOCK_TIME 2000 // durasi solenoid terbuka (ms)

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW); // pastikan relay mati di awal
  Serial.println("Sistem Kunci Solenoid siapss.");
}

void loop() {
  // simulasi: tekan 'u' di Serial Monitor untuk membuka kunci
  if (Serial.available()) {
    char cmd = Serial.read();
    if (cmd == 'u') {
      unlockDoor();
    }
  }
}

// --- Fungsi membuka kunci ---
void unlockDoor() {
  Serial.println("Membuka kunci...");
  digitalWrite(RELAY_PIN, LOW);   // aktifkan relay → solenoid ON
  delay(UNLOCK_TIME);              // tunggu beberapa detik
  digitalWrite(RELAY_PIN, HIGH);    // matikan relay → solenoid OFF
  Serial.println("Kunci terkunci kembali.");
}
