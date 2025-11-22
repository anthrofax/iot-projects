import serial
import time

# Konfigurasi port dan baudrate
PORT = "COM8"       # ubah sesuai port
BAUD = 115200

# Buka koneksi serial 
ser = serial.Serial(PORT, BAUD, timeout=1)
time.sleep(2)

print("Mulai membaca data dari ESP32... Tekan Ctrl+C untuk berhenti.\n")

try: 
    while True:
        line = ser.readline().decode('utf-8').strip()
        if line:
            print(f"Nilai Potensiometer: {line}")
        time.sleep(0.1)

except KeyboardInterrupt:
    print("\nProgram dihentikan oleh user.")

ser.close()