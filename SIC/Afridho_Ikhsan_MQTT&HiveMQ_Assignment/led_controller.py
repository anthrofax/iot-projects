import paho.mqtt.client as mqtt
import time

# --- Konfigurasi MQTT ---
mqtt_broker = "mqtt-dashboard.com"
mqtt_port = 1883
mqtt_topic = "sic/dibimbing/parallax/afridho/sub/led"  

def send_command(command):
    client = mqtt.Client()
    client.connect(mqtt_broker, mqtt_port, 60)
    client.publish(mqtt_topic, command)
    print(f"Terkirim: {command}")
    client.disconnect()

if __name__ == "__main__":
    print("Kontrol LED via MQTT...")
    send_command("ON")
    time.sleep(2)
    send_command("OFF")
    time.sleep(2)
    send_command("ON")
    print("Selesai.")