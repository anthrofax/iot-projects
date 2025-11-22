/* Fill-in information from Blynk Device Info here */
#define BLYNK_TEMPLATE_ID "TMPL61xvfpIPa"
#define BLYNK_TEMPLATE_NAME "Quickstart Device"
#define BLYNK_AUTH_TOKEN "PBUUoJAHYgS6UdX1cx8-OWhQJVnaIwqp"

#include <SPI.h>
#include <MFRC522.h>
#include <ESP32Servo.h>
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

#define RST_PIN 22  // Pin RST RFID
#define SS_PIN 5    // Pin SDA RFID
#define SERVO_PIN 13

// WiFi credentials
char ssid[] = "Reriska01";  // Ganti dengan nama WiFi Anda
char pass[] = "r3r15k401";  // Ganti dengan password WiFi Anda

MFRC522 rfid(SS_PIN, RST_PIN);  // Inisialisasi RFID
Servo myServo;

// Daftar kartu yang diizinkan (UID 4-byte)
byte authorizedUID_4byte[][4] = {
  { 0xE2, 0xA2, 0xD5, 0x05 },  // Kartu 1
                               // {0x95, 0x49, 0x98, 0x04}   // Kartu 2
};

// Daftar kartu yang diizinkan (UID 7-byte)
byte authorizedUID_7byte[][7] = {
  { 0x04, 0x3B, 0x17, 0x42, 0xFD, 0x6E, 0x80 }  // Contoh kartu 7-byte
};

bool isLocked = true;                  // Status servo: true = terkunci (0°), false = terbuka (90°)
unsigned long unlockTime = 0;          // Waktu ketika servo dibuka
const unsigned long lockDelay = 5000;  // Durasi servo terbuka (5 detik)

void setup() {
  Serial.begin(115200);
  Serial.println("SPI dimulai...");
  SPI.begin();
  Serial.println("RFID dimulai...");

  rfid.PCD_Init();
  myServo.attach(SERVO_PIN);  // Hubungkan servo ke pin GPIO
  myServo.write(0);           // Awalnya servo pada posisi terkunci (0°)

  Serial.println("Koneksi wifi dimulai...");
  WiFi.begin(ssid, pass);

  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.println("Menghubungkan ke WiFi...");
  }

  Serial.println("Terhubung ke WiFi!");

  Serial.println("Koneksi blynk dimulai...");
  // Koneksi WiFi dan Blynk
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  //    Tambahkan timeout untuk Blynk
  unsigned long startTime = millis();
  while (Blynk.connect() == false) {
    if (millis() - startTime > 10000) {  // Timeout 10 detik
      Serial.println("Gagal terhubung ke Blynk. Restarting...");
      ESP.restart();  // Restart ESP32 jika gagal terhubung
    }
  }

  Serial.println("Terhubung ke Blynk!");
  Serial.println("Scan kartu RFID...");
}

void loop() {
  Blynk.run();  // Jalankan Blynk

  // Periksa apakah ada kartu RFID
  if (!rfid.PICC_IsNewCardPresent()) {
    return;
  }

  // Baca UID kartu
  if (!rfid.PICC_ReadCardSerial()) {
    return;
  }

  // Cetak UID kartu yang dipindai
  printCardUID();

  // Pengecekan kondisional berdasarkan panjang UID
  bool isAuthorized = false;

  if (rfid.uid.size == 4) {
    // UID 4-byte
    for (int i = 0; i < sizeof(authorizedUID_4byte) / sizeof(authorizedUID_4byte[0]); i++) {
      if (memcmp(rfid.uid.uidByte, authorizedUID_4byte[i], 4) == 0) {
        isAuthorized = true;
        break;
      }
    }
  } else if (rfid.uid.size == 7) {
    // UID 7-byte
    for (int i = 0; i < sizeof(authorizedUID_7byte) / sizeof(authorizedUID_7byte[0]); i++) {
      if (memcmp(rfid.uid.uidByte, authorizedUID_7byte[i], 7) == 0) {
        isAuthorized = true;
        break;
      }
    }
  }

  if (isAuthorized) {
    Serial.println("Kartu diizinkan. Membuka kunci...");
    unlockLock();                        // Buka kunci dengan servo
    Blynk.virtualWrite(V1, "UNLOCKED");  // Kirim status ke Blynk
  } else {
    Serial.println("Kartu tidak diizinkan.");
    Blynk.virtualWrite(V1, "LOCKED");  // Kirim status ke Blynk
  }

  rfid.PICC_HaltA();  // Hentikan pembacaan kartu saat ini

  // Otomatis kunci kembali setelah waktu tertentu
  if (!isLocked && millis() - unlockTime >= lockDelay) {
    lockLock();                        // Kunci kembali dengan servo
    Blynk.virtualWrite(V1, "LOCKED");  // Kirim status ke Blynk
  }
}

void unlockLock() {
  myServo.write(90);  // Gerakkan servo ke posisi terbuka (90°)
  isLocked = false;
  unlockTime = millis();  // Catat waktu ketika kunci dibuka
  Serial.println("Kunci terbuka.");
}

void lockLock() {
  myServo.write(0);  // Gerakkan servo ke posisi terkunci (0°)
  isLocked = true;
  Serial.println("Kunci terkunci kembali.");
}

void printCardUID() {
  Serial.print("UID Kartu: ");
  for (byte i = 0; i < rfid.uid.size; i++) {
    Serial.print(rfid.uid.uidByte[i], HEX);  // Cetak byte dalam format HEX
    Serial.print(" ");                       // Tambahkan spasi antar byte
  }
  Serial.println();
}

// Fungsi untuk kontrol servo dari Blynk (Button Widget)
BLYNK_WRITE(V0) {
  int buttonState = param.asInt();  // Dapatkan nilai tombol (0 atau 1)
  if (buttonState == 1) {
    unlockLock();                        // Buka kunci jika tombol ditekan
    Blynk.virtualWrite(V1, "UNLOCKED");  // Kirim status ke Blynk
  } else {
    lockLock();                        // Kunci kembali jika tombol dilepas
    Blynk.virtualWrite(V1, "LOCKED");  // Kirim status ke Blynk
  }
}