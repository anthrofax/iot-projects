#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

// --- Konfigurasi Pin ---
#define LED_PIN 2
#define DHTPIN 4     // Pin data DHT11

// --- Tipe Sensor ---
#define DHTTYPE DHT11

// --- Konfigurasi WiFi ---
const char* ssid = "Reriska01";      
const char* password = "R3r15k401"; 

// --- Konfigurasi MQTT ---
const char* mqtt_server = "broker.hivemq.com"; 
const char* topic_dht_pub = "sic/dibimbing/parallax/afridho/pub/dht"; 
const char* topic_led_sub = "sic/dibimbing/parallax/afridho/sub/led"; 
String clientId = "ESP32-DHT11-" + String((uint32_t)ESP.getEfuseMac(), HEX);

WiFiClient espClient;
PubSubClient client(espClient);
DHT dht(DHTPIN, DHTTYPE);

// --- Callback MQTT untuk menerima perintah LED ---
void callback(char* topic, byte* payload, unsigned int length) {
  String msg;
  for (int i = 0; i < length; i++) {
    msg += (char)payload[i];
  }
  msg.trim();

  if (msg == "ON") {
    digitalWrite(LED_PIN, HIGH);
    Serial.println("LED ON");
  } else if (msg == "OFF") {
    digitalWrite(LED_PIN, LOW);
    Serial.println("LED OFF");
  }
}

// --- Fungsi koneksi WiFi ---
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

// --- Reconnect MQTT jika terputus ---
void reconnect() {
  while (!client.connected()) {
    Serial.print("Connecting to MQTT...");
    if (client.connect(clientId.c_str())) {
      Serial.println("connected!");
      client.subscribe(topic_led_sub); // Subscribe ke topik kontrol LED
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW); // Matikan LED saat startup

  dht.begin(); // Inisialisasi sensor DHT11

  setup_wifi();
  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);
}

void loop() {
  // Jika tidak terhubung ke MQTT, reconnect
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  // Baca nilai suhu dan kelembaban
  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();

  // Cek apakah pembacaan valid
  if (isnan(humidity) || isnan(temperature)) {
    Serial.println("Failed to read from DHT sensor!");
    return;
  }

  // Format data menjadi JSON string (opsional, bisa juga dikirim terpisah)
  char payload[100];
  sprintf(payload, "{\"temp\": %.1f, \"hum\": %.1f}", temperature, humidity);

  // Publish ke topik DHT
  client.publish(topic_dht_pub, payload);

  Serial.print("Temp: ");
  Serial.print(temperature);
  Serial.print(" °C | Hum: ");
  Serial.print(humidity);
  Serial.println(" %");

  delay(2000); // Kirim setiap 2 detik
}