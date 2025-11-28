#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include <EEPROM.h>
#include <Adafruit_Fingerprint.h>
#include <HardwareSerial.h>
#include <ArduinoJson.h>
#include <LiquidCrystal_I2C.h>
#include <DFRobotDFPlayerMini.h>
#include <SoftwareSerial.h> 

#define RXESP 16
#define TXESP 17
#define RXFP 25
#define TXFP 26
#define BUTTON 4
#define RELAY 21
#define RXDF 33
#define TXDF 32
#define IR_PIN 35
#define TRIG_PIN 27
#define ECHO_PIN 14
#define REED_PIN 22 

// const char* ssid = "UNM_GUEST";
// const char* password = "#UNMhuman1s";
// const char* ssid = "Aan";
// const char* password = "12345678";
const char* ssid = "khanza 4G";
const char* password = "31122004";
const char* botToken = "7880078980:AAFxqBsSCqQCII7XOSN4AazJvZhcg5qUcAI";
String chatID = "1822449321";

WiFiClientSecure client;
UniversalTelegramBot bot(botToken, client);

HardwareSerial ESPSerial(2); // UART2: RX=16, TX=17
HardwareSerial FPSerial(1); // UART1: RX=25, TX=26
SoftwareSerial DFSoftSerial(RXDF, TXDF);

Adafruit_Fingerprint finger = Adafruit_Fingerprint(&FPSerial);
DFRobotDFPlayerMini myDFPlayer; 

// untuk menyimpan id sidik jari
uint8_t id;
byte stored_id;
const int EEPROM_ADDR_ID = 1;  // Alamat EEPROM untuk menyimpan ID terakhir
long last_update_id = 0;  // Menyimpan ID update terakhir dari pesan Telegram

// inisalisasi lcd16x2
LiquidCrystal_I2C lcd(0x27, 16, 2); // I2C LCD

// untuk mengatur waktu interaksi untuk default lcd
unsigned long lastInteractionTime = 0;
const unsigned long LCD_TIMEOUT = 10000; // 10 detik
bool lcdDefaultDisplayed = false;

// untuk button agar menghindari terbaca debounce
bool lastStableState = HIGH;      // keadaan tombol terakhir yang sudah stabil
bool lastReading     = HIGH;      // pembacaan terakhir
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50; // waktu debounce (ms)
bool buttonHandle = false;

// untuk menghitung sidik jari yang gagal
int gagalFingerprint = 0;
const int BATAS_GAGAL = 5;

// UNTUK IR DAN ULTRASONIC
bool paketTerdeteksi = false;
bool kotakPenuh = false;

const int jarakPenuh = 5;   // cm, jika jarak ≤ ini → dianggap penuh

// mneghitung reed switch
bool doorClosed = true;
unsigned long doorClosedTime = 0;
unsigned long doorOpenTime = 0;
bool doorEverOpened = false;
bool fotoSudahDiambil = false;
bool alarmTriggered = false;

unsigned long relayOnTime = 0;
const unsigned long MAX_RELAY_ON_TIME = 15000; // 15 detik
const unsigned long MAX_OPEN_TIME = 20000;     // 20 detik pintu terbuka

bool RelayStatus = false;

// untuk spam alarm peringatan
bool alarmActive = false;              // status alarm
unsigned long lastAlarmPlay = 0;       // waktu terakhir play
const unsigned long alarmInterval = 8000; // durasi audio (8 detik)

// untuk spam pesan jika kurir menekan button
bool pesanActive = false;
unsigned long lastPesanActive = 0;
const unsigned long pesanInterval = 2000;

// fungsi untuk menampilkan default di lcd 16x2
void showDefaultLCD() {
  lcd.clear();
  lcd.setCursor(3, 0);
  lcd.print("Smart Box");
  lcd.setCursor(1, 1);
  lcd.print("Penerima Paket");
  lcdDefaultDisplayed = true;
}

// void showDefaultLCD() {
//   // Efek scroll masuk untuk "Smart Box" dan "Penerima Paket"
//   String line1 = "Smart Box";
//   String line2 = "Penerima Paket";

//   for (int pos = 16; pos >= 3; pos--) {
//     lcd.clear();
//     lcd.setCursor(pos, 0);
//     lcd.print(line1);
//     lcd.setCursor(pos - 2, 1);
//     lcd.print(line2);
//     delay(100);
//   }

//   delay(3000); // Tampilkan selama 3 detik

//   // Efek ketik untuk "Tekan Button" dan "Untuk Kurir"
//   lcd.clear();
//   lcd.setCursor(2, 0);
//   String line3 = "Tekan Tombol";
//   for (char c : line3) {
//     lcd.print(c);
//     delay(100);
//   }

//   lcd.setCursor(2, 1);
//   String line4 = "Untuk Kurir!";
//   for (char c : line4) {
//     lcd.print(c);
//     delay(100);
//   }

//   delay(500); // Tampilkan selama 3 detik

//   lcdDefaultDisplayed = true;
// }

// Fungsi untuk memperbarui proses iterasi lcd
void updateLastInteraction() {
  lastInteractionTime = millis();
  lcdDefaultDisplayed = false;
}

// Fungsi baca jarak ultrasonic
long bacaUltrasonic() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long durasi = pulseIn(ECHO_PIN, HIGH, 20000); // timeout 20 ms
  long jarak = durasi * 0.034 / 2; // konversi ke cm
  return jarak;
}

void nyalakanRelay() {
  RelayStatus = true;
  doorEverOpened = false;   // reset siklus buka–tutup
  relayOnTime = millis();
  digitalWrite(RELAY, LOW);
  updateLastInteraction();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Pintu Box");
  lcd.setCursor(0, 1);
  lcd.print("Sudah Terbuka!");
  myDFPlayer.volume(30);
  myDFPlayer.play(9);
}

void nyalakanRelay2() {
  RelayStatus = true;
  doorEverOpened = false;   // reset siklus buka–tutup
  relayOnTime = millis();
  digitalWrite(RELAY, LOW);
  updateLastInteraction();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Pintu Box");
  lcd.setCursor(0, 1);
  lcd.print("Sudah Terbuka!");
  myDFPlayer.volume(30);
  myDFPlayer.play(12);
}


void matikanRelay() {
  RelayStatus = false;
  digitalWrite(RELAY, HIGH);
  updateLastInteraction();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Pintu Box");
  lcd.setCursor(0, 1);
  lcd.print("Sudah Terkunci!");
}


unsigned long lastCheck = 0;

// Deklarasi fungsi untuk fingerprint
uint8_t enrollFingerprint(uint8_t id);  // Fungsi untuk mendaftarkan sidik jari
uint8_t getFingerprintID();  // Fungsi untuk memverifikasi sidik jari
uint8_t deleteFingerprint(uint8_t id);  // Fungsi untuk menghapus sidik jari berdasarkan ID
bool resetFingerprint();  // Fungsi untuk menghapus semua sidik jari yang tersimpan
void listStoredFingerprints();  // Fungsi untuk menampilkan daftar ID sidik jari yang tersimpan
