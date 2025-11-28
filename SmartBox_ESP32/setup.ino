void setup() {
  Serial.begin(115200);
  EEPROM.begin(512); // Alokasi EEPROM 512 byte
  ESPSerial.begin(115200, SERIAL_8N1, RXESP, TXESP);// untuk komunikasi dengann esp32 cam
  FPSerial.begin(57600, SERIAL_8N1, RXFP, TXFP); // Untuk fingerprint sensor
  DFSoftSerial.begin(9600);                    // DFPlayer via SoftwareSerial ✅
  delay(500);// untuk dfplayer mini
  pinMode(IR_PIN, INPUT);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUTTON, INPUT_PULLUP);
  pinMode(REED_PIN, INPUT_PULLUP);  
  pinMode(RELAY, OUTPUT);
  digitalWrite(RELAY, HIGH);
  WiFi.begin(ssid, password);
  client.setInsecure(); // Untuk bypass sertifikat SSL

  //LCD
  Wire.begin(18, 19); // SDA = GPIO18, SCL = GPIO19
  lcd.init();
  lcd.backlight();

  while (WiFi.status() != WL_CONNECTED) {
    Serial.println("Mencoba menghubungkan ke wifi.....");
    lcd.setCursor(0, 0);
    lcd.print("Menunggu Wifi");
    delay(1500);
    lcd.clear();
    delay(500);
  }

    // cek dfplayer mini
  if (myDFPlayer.begin(DFSoftSerial)) {
    Serial.println("✅ DFPlayer terdeteksi");
    myDFPlayer.volume(30);
    myDFPlayer.play(22);
  } else {
    Serial.println("⚠️ DFPlayer tidak terdeteksi");
  }

  Serial.println("\nTerhubung ke WiFi");
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Terhubung!");
  lcd.setCursor(0, 1);
  lcd.print(WiFi.localIP());
  delay(3500);

  // cek sensor fingerprint
  if (finger.verifyPassword()) {
    Serial.println("✅ Sensor sidik jari terdeteksi!");
  } else {
    bot.sendMessage(chatID, "❌ Gagal terhubung ke sensor fingerprint.");
    Serial.println("❌ Gagal mendeteksi sensor. Cek wiring dan baudrate.");
    while (1) delay(1);
  }
  
  showDefaultLCD();
  bot.sendMessage(String(chatID), "TEKAN /start untuk memulai");
  myDFPlayer.volume(30);
  myDFPlayer.play(18);
  finger.getParameters();  // Mengambil parameter sensor sidik jari

  stored_id = EEPROM.read(EEPROM_ADDR_ID);  // Membaca ID terakhir yang tersimpan di EEPROM
  if (stored_id == 0xFF) stored_id = 0;  // Jika EEPROM kosong, mulai dari ID 0
}