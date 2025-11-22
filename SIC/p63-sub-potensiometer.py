import paho.mqtt.client as mqtt

# Konfigurasi MQTT
mqtt_broker = "your-mqtt-broker"
mqtt_port = 1883
mqtt_topic = "your-mqtt-topic"

def on_message(client, userdata, msg):
    print(f"{msg.topic}: {msg.payload.decode()}")

client = mqtt.Client()
client.connect(mqtt_broker, mqtt_port, 60)
client.subscribe(mqtt_topic)
client.on_message = on_message
client.loop_forever()
