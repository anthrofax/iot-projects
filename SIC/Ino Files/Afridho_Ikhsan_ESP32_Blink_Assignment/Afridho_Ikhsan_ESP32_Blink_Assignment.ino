#define LED_PIN 2
unsigned long startTime = 0;
unsigned int blinkTime = 0;

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  Serial.println("Program LED Blink & Serial Monitor dimulai.");

}

void loop() {
  for (int i = 0; i < 5; i++) {
    blinkTime++;
    digitalWrite(LED_PIN, HIGH);
    startTime = micros();
    Serial.println("Time: " + String(startTime) + "ms - LED: ON - Blink count: " + String(blinkTime));
    delay(200);
    digitalWrite(LED_PIN, LOW);
    startTime = micros();
    Serial.println("Time: " + String(startTime) + "ms - LED: OFF - Blink count: " + String(blinkTime));
    delay(200);
  }
  
  delay(2000);
}
