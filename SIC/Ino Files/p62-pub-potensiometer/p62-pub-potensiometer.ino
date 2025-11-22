#include <WiFi.h>
#include <PubSubClient.h>

#define POT_PIN 34

// Konfigurasi WiFi
const char* ssid = "your-wifi-ssid";
const char* password = "your-wifi-pass";

// Konfigurasi MQTT
const char* mqtt_server = "your-mqtt-broker";
const int mqtt_port = 1883;
const char* mqtt_topic = "your-mqtt-topic";
String clientId = "ESP32Client-" + String((uint32_t)ESP.getEfuseMac(), HEX);

WiFiClient espClient;
PubSubClient client(espClient);

// Fungsi koneksi ke WiFi
void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("Menghubungkan ke WiFi: ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.println("WiFi terhubung");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
}

// Fungsi untuk reconnect MQTT jika koneksi terputus
void reconnect() {
  while (!client.connected()) {
    Serial.print("Menghubungkan ke broker MQTT...");
    if (client.connect(clientId.c_str())) {  // client ID unik
      Serial.println("Terhubung!");
    } else {
      Serial.print("Gagal, rc=");
      Serial.print(client.state());
      Serial.println(" Coba lagi dalam 5 detik");
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  // Baca nilai potensiometer (0 - 4095)
  int potValue = analogRead(POT_PIN);

  // Konversi ke string untuk dikirim via MQTT
  char msg[10];
  sprintf(msg, "%d", potValue);

  // Publish ke topik
  client.publish(mqtt_topic, msg);

  Serial.print("Data terkirim ke MQTT: ");
  Serial.println(msg);

  delay(2000);  // kirim setiap 2 detik
}
