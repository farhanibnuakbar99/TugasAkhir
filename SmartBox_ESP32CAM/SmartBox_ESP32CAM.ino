#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"
#include "esp_camera.h"
#include <UniversalTelegramBot.h>
#include <ArduinoJson.h>

// === Konfigurasi Pin ===
#define FLASH_LED_PIN 4

// Konfigurasi WiFi & Telegram
// const char* ssid     = "UNM_GUEST";
// const char* password = "#UNMhuman1s";
const char* ssid = "khanza 4G";
const char* password = "31122004";
String botToken      = "7880078980:AAFxqBsSCqQCII7XOSN4AazJvZhcg5qUcAI";
String chatID        = "1822449321";

WiFiClientSecure clientTCP;
UniversalTelegramBot bot(botToken, clientTCP);

// === Pin Mapping ESP32-CAM (AI Thinker) ===
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27

#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5

#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

// === Konfigurasi Kamera ===
void configInitCamera() {
  camera_config_t config;
  config.ledc_channel   = LEDC_CHANNEL_0;
  config.ledc_timer     = LEDC_TIMER_0;
  config.pin_d0         = Y2_GPIO_NUM;
  config.pin_d1         = Y3_GPIO_NUM;
  config.pin_d2         = Y4_GPIO_NUM;
  config.pin_d3         = Y5_GPIO_NUM;
  config.pin_d4         = Y6_GPIO_NUM;
  config.pin_d5         = Y7_GPIO_NUM;
  config.pin_d6         = Y8_GPIO_NUM;
  config.pin_d7         = Y9_GPIO_NUM;
  config.pin_xclk       = XCLK_GPIO_NUM;
  config.pin_pclk       = PCLK_GPIO_NUM;
  config.pin_vsync      = VSYNC_GPIO_NUM;
  config.pin_href       = HREF_GPIO_NUM;
  config.pin_sscb_sda   = SIOD_GPIO_NUM;
  config.pin_sscb_scl   = SIOC_GPIO_NUM;
  config.pin_pwdn       = PWDN_GPIO_NUM;
  config.pin_reset      = RESET_GPIO_NUM;
  config.xclk_freq_hz   = 20000000;
  config.pixel_format   = PIXFORMAT_JPEG;

  if (psramFound()) {
    config.frame_size   = FRAMESIZE_UXGA;
    config.jpeg_quality = 10;
    config.fb_count     = 2;
  } else {
    config.frame_size   = FRAMESIZE_SVGA;
    config.jpeg_quality = 12;
    config.fb_count     = 1;
  }

  // Inisialisasi kamera
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("❌ Camera init failed (error 0x%x)\n", err);
    delay(1000);
    ESP.restart();
  }

  // Konfigurasi sensor kamera flip horizontal/vertikal
  sensor_t * s = esp_camera_sensor_get();
  s->set_framesize(s, FRAMESIZE_CIF);
  s->set_vflip(s, false);
  s->set_hmirror(s, true);
}

// === Flush Frame Lama ===
void flushAllFrames() {
  Serial.println("Flushing old camera frames...");
  for (int i = 0; i < 10; i++) {
    camera_fb_t * tempFb = esp_camera_fb_get();
    if (tempFb) {
      esp_camera_fb_return(tempFb);
      delay(50);
    }
  }
}

// === Kirim Foto ke Telegram ===
String sendPhotoTelegram() {
  const char* myDomain = "api.telegram.org";
  String getAll = "";
  String getBody = "";

  flushAllFrames();
  camera_fb_t * fb = esp_camera_fb_get();

  if (!fb) {
    Serial.println("❌ Camera capture failed");
    delay(1000);
    ESP.restart();
    return "Camera capture failed";
  }

  Serial.println("Connect to " + String(myDomain));
  if (clientTCP.connect(myDomain, 443)) {
    Serial.println("Connection successful");

    // Buat header & footer multipart request
    String head = "--electroniclinic\r\n"
                  "Content-Disposition: form-data; name=\"chat_id\";\r\n\r\n" + chatID +
                  "\r\n--electroniclinic\r\n"
                  "Content-Disposition: form-data; name=\"photo\"; filename=\"esp32-cam.jpg\"\r\n"
                  "Content-Type: image/jpeg\r\n\r\n";

    String tail = "\r\n--electroniclinic--\r\n";
    uint16_t imageLen = fb->len;
    uint16_t extraLen = head.length() + tail.length();
    uint16_t totalLen = imageLen + extraLen;

    // Kirim request ke Telegram
    clientTCP.println("POST /bot" + botToken + "/sendPhoto HTTP/1.1");
    clientTCP.println("Host: " + String(myDomain));
    clientTCP.println("Content-Length: " + String(totalLen));
    clientTCP.println("Content-Type: multipart/form-data; boundary=electroniclinic");
    clientTCP.println();
    clientTCP.print(head);

    // Kirim data gambar dalam potongan
    uint8_t *fbBuf = fb->buf;
    size_t fbLen = fb->len;
    for (size_t n = 0; n < fbLen; n += 1024) {
      if (n + 1024 < fbLen) {
        clientTCP.write(fbBuf, 1024);
        fbBuf += 1024;
      } else if (fbLen % 1024 > 0) {
        size_t remainder = fbLen % 1024;
        clientTCP.write(fbBuf, remainder);
      }
    }

    clientTCP.print(tail);
    esp_camera_fb_return(fb);

    // Tunggu respons
    int waitTime = 10000;
    long startTimer = millis();
    bool state = false;

    while ((startTimer + waitTime) > millis()) {
      delay(100);
      while (clientTCP.available()) {
        char c = clientTCP.read();
        if (state) getBody += String(c);
        if (c == '\n') {
          if (getAll.length() == 0) state = true;
          getAll = "";
        } else if (c != '\r') {
          getAll += String(c);
        }
        startTimer = millis();
      }
      if (getBody.length() > 0) break;
    }

    clientTCP.stop();
    Serial.println(getBody);
  } else {
    getBody = "❌ Connection to api.telegram.org failed.";
    Serial.println(getBody);
  }
  return getBody;
}

// === Capture Foto dengan Flash ===
void captureWithFlash() {
  digitalWrite(FLASH_LED_PIN, HIGH);
  delay(100);
  sendPhotoTelegram();
  digitalWrite(FLASH_LED_PIN, LOW);
}

// === Setup ===
void setup() {
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0); // Matikan brownout detector
  pinMode(FLASH_LED_PIN, OUTPUT);

  Serial.begin(115200);
  configInitCamera();

  // Koneksi WiFi
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  clientTCP.setCACert(TELEGRAM_CERTIFICATE_ROOT);
  Serial.print("\n Mencoba menghubungkan ESP32-CAM ke WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\n✅ ESP32-CAM terhubung ke WiFi");
  Serial.println("...");
  Serial.println("✅ ESP32-CAM Berhasil terhubung dengan ESP32");
  bot.sendMessage(chatID, "📸 ESP32-CAM siap digunakan!");
}

// === Loop ===
void loop() {
  if (Serial.available()) {
    String command = Serial.readStringUntil('\n');
    command.trim();

    if (command == "FOTO" || command == "FOTO2") {
      Serial.println("Ambil");
      Serial.flush();

      if (command == "FOTO") captureWithFlash();
      else sendPhotoTelegram();

      Serial.println("Selesai");
      Serial.flush();
    } else if (command == "FOTO3") {
      Serial.println("Pencuri");
      captureWithFlash(); 
    }
  }
}