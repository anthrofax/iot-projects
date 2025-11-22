#define LDR_NODE 34
#define LDR_ANALOG_NODE 4

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  pinMode(LDR_NODE, INPUT);
  pinMode(LDR_ANALOG_NODE, INPUT);
}

void loop() {
  // put your main code here, to run repeatedly:
  int lightIntensity = analogRead(LDR_NODE);
  int lightAnalogIntensity = analogRead(LDR_ANALOG_NODE);

  int currentTime = micros();
  Serial.print("Intensitas Cahaya Digital pada " + String(currentTime) + "ms: ");
  Serial.println(lightIntensity);
  Serial.print("Intensitas Cahaya Analog pada " + String(currentTime) + "ms: ");
  Serial.println(lightAnalogIntensity);
  delay(500);
}
