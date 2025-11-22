String inputData = "";

void setup() {
  Serial.begin(115200);
  Serial.println("Ketik sesuatu:");
}

void loop() {
  if (Serial.available() > 0) {
    inputData = Serial.readString();
    Serial.print("Kamu mengetik: ");
    Serial.println(inputData);
  }
}
