#define LED_PIN 2

void setup() {
  Serial.begin(115200); // Inisialisasi serial commincation
  pinMode(LED_PIN, OUTPUT);
  Serial.println("ESP32 Blink Program Started");
  Serial.println("LED pin: GPIO 2");
}

void loop() {
  digitalWrite(LED_PIN, HIGH);
  Serial.println(f"LED status: ON");
  delay(1000);
  digitalWrite(LED_PIN, LOW);
  Serial.println("LED status: OFF");
  delay(1000);
}
