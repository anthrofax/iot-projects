String inputData = "";
const int ledPin = 2;

void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  Serial.println("Ketik sesuatu:");
}

void loop() {
  if (Serial.available() > 0) {
    inputData = Serial.readString();
    inputData.trim();
    Serial.print("Kamu mengetik: ");
    Serial.println(inputData);

    if (inputData == "on") {
      // Menyalakan LED
      digitalWrite(ledPin, HIGH);
    } else if (inputData == "off") {
      // Mematikan LED
      digitalWrite(ledPin, LOW);
    }
  }
}
