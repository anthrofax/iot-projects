/* Fill-in information from Blynk Device Info here */
#define BLYNK_TEMPLATE_ID "TMPL61xvfpIPa"
#define BLYNK_TEMPLATE_NAME "Quickstart Device"
#define BLYNK_AUTH_TOKEN "PBUUoJAHYgS6UdX1cx8-OWhQJVnaIwqp"

#include <SPI.h>
#include <MFRC522.h>
#include <ESP32Servo.h>
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

// Pin Definitions
#define RST_PIN 2           // Pin RST RFID
#define SS_PIN 15           // Pin SDA RFID
#define SERVO_PIN 4         // Pin servo
#define BUZZER_PIN 17       // Pin buzzer
#define PIR_PIN 16          // Pin PIR sensor
#define REED_SWITCH_PIN 18  // Pin reed switch

// WiFi credentials
char ssid[] = "Reriska01";  // Ganti dengan nama WiFi Anda
char pass[] = "r3r15k401";  // Ganti dengan password WiFi Anda

// Camera configuration for ESP32-CAM
#define CAMERA_MODEL_AI_THINKER
#include "camera_pins.h"

// Inisialisasi komponen
MFRC522 rfid(SS_PIN, RST_PIN);  // Inisialisasi RFID
Servo myServo;

// Daftar kartu yang diizinkan (UID 4-byte)
byte authorizedUID_4byte[][4] = {
  { 0xE2, 0xA2, 0xD5, 0x05 },  // Kartu 1
};

// Daftar kartu yang diizinkan (UID 7-byte)
byte authorizedUID_7byte[][7] = {
  { 0x04, 0x3B, 0x17, 0x42, 0xFD, 0x6E, 0x80 }  // Contoh kartu 7-byte
};

// Variabel global
bool isLocked = true;                  // Status servo: true = terkunci (0°), false = terbuka (90°)
unsigned long unlockTime = 0;          // Waktu ketika servo dibuka
const unsigned long lockDelay = 5000;  // Durasi servo terbuka (5 detik)

void setup() {
  Serial.begin(115200);

  // Inisialisasi SPI dan RFID
  SPI.begin();
  rfid.PCD_Init();

  // Inisialisasi servo
  myServo.attach(SERVO_PIN);
  myServo.write(0);  // Awalnya servo pada posisi terkunci (0°)

  // Inisialisasi pin untuk sensor dan aktuator
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(PIR_PIN, INPUT);
  pinMode(REED_SWITCH_PIN, INPUT_PULLUP);

  // Inisialisasi WiFi
  WiFi.begin(ssid, pass);
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.println("Menghubungkan ke WiFi...");
  }
  Serial.println("Terhubung ke WiFi!");

  // Inisialisasi Blynk
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
  unsigned long startTime = millis();
  while (Blynk.connect() == false) {
    if (millis() - startTime > 10000) {  // Timeout 10 detik
      Serial.println("Gagal terhubung ke Blynk. Restarting...");
      ESP.restart();  // Restart ESP32 jika gagal terhubung
    }
  }
  Serial.println("Terhubung ke Blynk!");

  // Inisialisasi kamera
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;

  if (psramFound()) {
    config.frame_size = FRAMESIZE_UXGA;  // Resolusi tinggi
    config.jpeg_quality = 10;            // Kualitas JPEG
    config.fb_count = 2;
  } else {
    config.frame_size = FRAMESIZE_SVGA;  // Resolusi rendah
    config.jpeg_quality = 12;
    config.fb_count = 1;
  }

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Kamera gagal diinisialisasi dengan error 0x%x", err);
    return;
  }

  Serial.println("Sistem siap digunakan...");
}

void loop() {
  // RFID
  handleRFID();

  // PIR Sensor
  handlePIR();

  // Reed Switch
  handleReedSwitch();

  // Auto-lock
  if (!isLocked && millis() - unlockTime >= lockDelay) {
    lockLock();
  }

  // Jalankan Blynk
  Blynk.run();
}

// Fungsi untuk menangani RFID
void handleRFID() {
  if (rfid.PICC_IsNewCardPresent() && rfid.PICC_ReadCardSerial()) {
    printCardUID();

    bool isAuthorized = false;
    if (rfid.uid.size == 4) {
      for (int i = 0; i < sizeof(authorizedUID_4byte) / sizeof(authorizedUID_4byte[0]); i++) {
        if (memcmp(rfid.uid.uidByte, authorizedUID_4byte[i], 4) == 0) {
          isAuthorized = true;
          break;
        }
      }
    } else if (rfid.uid.size == 7) {
      for (int i = 0; i < sizeof(authorizedUID_7byte) / sizeof(authorizedUID_7byte[0]); i++) {
        if (memcmp(rfid.uid.uidByte, authorizedUID_7byte[i], 7) == 0) {
          isAuthorized = true;
          break;
        }
      }
    }

    if (isAuthorized) {
      unlockLock();
    } else {
      triggerBuzzer();
    }

    rfid.PICC_HaltA();
  }
}

// Fungsi untuk menangani PIR
void handlePIR() {
  static unsigned long lastDetectionTime = 0;  // Untuk mencegah deteksi berulang
  int pirState = digitalRead(PIR_PIN);

  if (pirState == HIGH && (millis() - lastDetectionTime > 5000)) {  // Minimal delay 5 detik
    Serial.println("Gerakan terdeteksi! Mengambil gambar...");
    takeAndSendPhoto();
    lastDetectionTime = millis();  // Catat waktu deteksi terakhir
  }

  if (pirState == HIGH) {
    Blynk.virtualWrite(V2, "Motion Detected");  // Kirim status ke Blynk
  } else {
    Blynk.virtualWrite(V2, "No Motion");  // Kirim status ke Blynk
  }
}

// Fungsi untuk menangani Reed Switch
void handleReedSwitch() {
  int reedState = digitalRead(REED_SWITCH_PIN);
  if (reedState == LOW) {
    Serial.println("Pintu terkunci.");
    Blynk.virtualWrite(V3, "Door Locked");  // Kirim status ke Blynk
  } else {
    Serial.println("Pintu tidak terkunci.");
    Blynk.virtualWrite(V3, "Door Unlocked");  // Kirim status ke Blynk
  }
}

// Fungsi untuk membuka kunci
void unlockLock() {
  myServo.write(90);  // Gerakkan servo ke posisi terbuka (90°)
  isLocked = false;
  unlockTime = millis();  // Catat waktu ketika kunci dibuka
  Serial.println("Kunci terbuka.");
  Blynk.virtualWrite(V1, "UNLOCKED");  // Kirim status ke Blynk
}

// Fungsi untuk mengunci kembali
void lockLock() {
  myServo.write(0);  // Gerakkan servo ke posisi terkunci (0°)
  isLocked = true;
  Serial.println("Kunci terkunci kembali.");
  Blynk.virtualWrite(V1, "LOCKED");  // Kirim status ke Blynk
}

// Fungsi untuk memicu buzzer
void triggerBuzzer() {
  digitalWrite(BUZZER_PIN, HIGH);  // Nyalakan buzzer
  delay(500);                      // Bunyi selama 500ms
  digitalWrite(BUZZER_PIN, LOW);   // Matikan buzzer
}

// Fungsi untuk mencetak UID kartu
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
    unlockLock();  // Buka kunci jika tombol ditekan
  } else {
    lockLock();  // Kunci kembali jika tombol dilepas
  }
}

// Fungsi untuk mengambil dan mengirim gambar
void takeAndSendPhoto() {
  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) {
    Serial.println("Gagal mengambil gambar");
    return;
  }

  Serial.println("Gambar berhasil diambil. Mengonversi ke Base64...");
  size_t jpgLen = fb->len;
  uint8_t *jpgBuf = fb->buf;

  // Konversi gambar ke Base64
  size_t base64Size = base64_enc_len(jpgLen);
  char *base64Buffer = (char *)malloc(base64Size);
  if (!base64Buffer) {
    Serial.println("Gagal mengalokasikan memori untuk Base64");
    esp_camera_fb_return(fb);
    return;
  }

  base64_encode(base64Buffer, (const unsigned char *)jpgBuf, jpgLen);
  Serial.println("Gambar berhasil dikonversi ke Base64. Mengirim ke Blynk...");

  // Kirim gambar ke Blynk
  Blynk.virtualWrite(V4, base64Buffer);  // Kirim gambar ke virtual pin V4
  free(base64Buffer);
  esp_camera_fb_return(fb);

  Serial.println("Gambar berhasil dikirim ke Blynk.");
}