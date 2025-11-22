// Afridho Ikhsan
// Universitas Singaperbangsa Karawang
// Team Parallax

#include <Arduino.h>
#include <DHT.h>

// --- Pin DHT ---
#define DHTPIN 18
#define DHTTYPE DHT22

DHT dht(DHTPIN, DHTTYPE);

void setup() {
  Serial.begin(115200);
  dht.begin();
  Serial.println("Temperature (C),Humidity (%)");
}

void loop() {
  float temp = dht.readTemperature();
  float hum = dht.readHumidity();

  if (isnan(temp) || isnan(hum)) {
    Serial.println("Error membaca sensor DHT11!");
    delay(2000);
    return;
  }

  // Format CSV: suhu,kelembaban
  Serial.print(temp);
  Serial.print(",");
  Serial.println(hum);

  delay(2000);
}
