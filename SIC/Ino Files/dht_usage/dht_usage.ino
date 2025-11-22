#include "DHT.h"

#define DHTPIN 4
#define DHTTYPE DHT21   

DHT dht(DHTPIN, DHTTYPE);

void setup() {
  Serial.begin(115200);
  dht.begin();
  Serial.println("DHT11 program has already started.");
}

void loop() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();

  if (isnan(t) || isnan(h)) {
    Serial.println("Failed to read!");
  } else {
    Serial.print("T: ");
    Serial.print(t);
    Serial.print("°C | H: ");
    Serial.print(h);
    Serial.println("%");
  }

  delay(5000);
}