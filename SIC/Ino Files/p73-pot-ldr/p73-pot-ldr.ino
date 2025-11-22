#include <WiFi.h>
#include <PubSubClient.h>

// Pinout
#define POT_PIN 34
#define LDR_PIN 35

// Konfigurasi WiFi
const char* ssid = "your-wifi-ssid";
const char* password = "your-wifi-pass";

// Konfigurasi MQTT
const char* mqtt_server = "your-mqtt-broker";
const char* topic_pot = "your-mqtt-topic";
const char* topic_ldr = "your-mqtt-topic";
String clientId = "ESP32Client-" + String((uint32_t)ESP.getEfuseMac(), HEX);

WiFiClient espClient;
PubSubClient client(espClient);

// Fungsi koneksi ke WiFi
void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("Connecting to WiFi...");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");
}

// Fungsi untuk reconnect MQTT jika koneksi terputus
void reconnect() {
  while (!client.connected()) {
    Serial.print("Connecting to MQTT...");
    if (client.connect(clientId.c_str())) {
      Serial.println("connected!");
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(POT_PIN, INPUT);
  pinMode(LDR_PIN, INPUT);

  setup_wifi();
  client.setServer(mqtt_server, 1883);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  // Baca nilai potensiometer & LDR (0 - 4095)
  int potValue = analogRead(POT_PIN);
  int ldrValue = analogRead(LDR_PIN);

  // Konversi ke string untuk dikirim via MQTT
  char payload_pot[10];
  char payload_ldr[10];
  sprintf(payload_pot, "%d", potValue);
  sprintf(payload_ldr, "%d", ldrValue);

  // Publish ke topik
  client.publish(topic_pot, payload_pot);
  client.publish(topic_ldr, payload_ldr);

  Serial.print("Pot: ");
  Serial.print(potValue);
  Serial.print(" | LDR: ");
  Serial.println(ldrValue);

  delay(2000); // kirim setiap 2 detik
}
