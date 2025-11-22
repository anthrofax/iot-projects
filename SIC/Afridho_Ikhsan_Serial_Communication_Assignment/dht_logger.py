import serial
import csv
import time

port = "COM8"   
baudrate = 115200

ser = serial.Serial(port, baudrate, timeout=1)
time.sleep(2) 

filename = "dht_data.csv"

with open(filename, 'w', newline='') as file:
    writer = csv.writer(file)
    writer.writerow(["Timestamp", "Temperature (C)", "Humidity (%)"])

    print("Membaca data dari ESP32... (Tekan Ctrl+C untuk berhenti)\n")

    try:
        while True:
            line = ser.readline().decode('utf-8').strip()
            if line and ',' in line:
                try:
                    temp, hum = line.split(',')
                    timestamp = time.strftime("%Y-%m-%d %H:%M:%S")
                    writer.writerow([timestamp, temp, hum])
                    print(f"{timestamp} | Suhu: {temp}°C | Kelembaban: {hum}%")
                except ValueError:
                    print("Data tidak valid:", line)
    except KeyboardInterrupt:
        print("\nProgram dihentikan.")
        ser.close()
