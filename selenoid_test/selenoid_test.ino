// Pin relay yang terhubung ke Arduino
const int relayPin = 5;

void setup() {
  // Inisialisasi pin relay sebagai OUTPUT
  pinMode(relayPin, OUTPUT);

  // Awalnya matikan relay (LOW = OFF, HIGH = ON tergantung relay)
  digitalWrite(relayPin, HIGH);

  // Serial monitor untuk debugging
  Serial.begin(115200);
  Serial.println("Pengujian Solenoid Lock dengan Relay");
}

void loop() {
  // Aktifkan relay (ON)
  Serial.println("Mengaktifkan Solenoid Lock...");
  digitalWrite(relayPin, HIGH); // HIGH untuk menghidupkan relay
  delay(2000); // Tahan selama 2 detik

  // Matikan relay (OFF)
  Serial.println("Mematikan Solenoid Lock...");
  digitalWrite(relayPin, LOW); // LOW untuk mematikan relay
  delay(2000); // Tahan selama 2 detik
}