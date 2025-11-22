import paho.mqtt.client as mqtt

# --- Konfigurasi MQTT ---
mqtt_broker = "your-mqtt-broker" 
mqtt_port = 1883
mqtt_topic = "sic/dibimbing/parallax/afridho/pub/dht"  

def on_connect(client, userdata, flags, rc):
    print(f"Connected with result code {rc}")
    client.subscribe(mqtt_topic)

def on_message(client, userdata, msg):
    print(f"[{msg.topic}] {msg.payload.decode()}")

# Inisialisasi client
client = mqtt.Client()
client.on_connect = on_connect
client.on_message = on_message

# Koneksi dan mulai loop
client.connect(mqtt_broker, mqtt_port, 60)
client.loop_forever()