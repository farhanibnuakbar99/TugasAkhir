// Fungsi untuk mendaftarkan sidik jari
uint8_t enrollFingerprint(uint8_t id) {
  int p = -1;

  // memanggil fungsi updateLastInteraction
  updateLastInteraction();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Letakkan");
  lcd.setCursor(0, 1);
  lcd.print("Jari Id: ");
  lcd.print(id);

  bot.sendMessage(chatID, "Letakkan jari untuk ID " + String(id));
  myDFPlayer.volume(30);
  myDFPlayer.play(2);

  uint32_t timeout = millis() + 10000;
  while ((p = finger.getImage()) != FINGERPRINT_OK) {
    if (millis() > timeout) {
      // memanggil fungsi updateLastInteraction
      updateLastInteraction(); 
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Time out ");
      lcd.setCursor(0, 1);
      lcd.print("Menunggu Jari");
      bot.sendMessage(chatID, "❌ Timeout menunggu jari.");
      myDFPlayer.volume(30);
      myDFPlayer.play(1);
      return p;
    }
    delay(100);
  }

  if ((p = finger.image2Tz(1)) != FINGERPRINT_OK) return p;
  // memanggil fungsi updateLastInteraction
  updateLastInteraction();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Angkat");
  lcd.setCursor(0, 1);
  lcd.print("Jari");
  myDFPlayer.volume(30);
  myDFPlayer.play(3);
  bot.sendMessage(chatID, "Angkat jari...");
  delay(500);

  // memanggil fungsi updateLastInteraction
  updateLastInteraction();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Letakkan");
  lcd.setCursor(0, 1);
  lcd.print("Jari yg sama");
  myDFPlayer.volume(30);
  myDFPlayer.play(4);
  bot.sendMessage(chatID, "Letakkan lagi jari yang sama...");

  timeout = millis() + 10000;
  while ((p = finger.getImage()) != FINGERPRINT_OK) {
    if (millis() > timeout) {
      // memanggil fungsi updateLastInteraction
      updateLastInteraction();
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Timeot");
      lcd.setCursor(0, 1);
      lcd.print("menunggu jari");
      myDFPlayer.volume(30);
      myDFPlayer.play(1);
      bot.sendMessage(chatID, "❌ Timeout menunggu jari kedua.");
      return p;
    }
    delay(100);
  }

  if ((p = finger.image2Tz(2)) != FINGERPRINT_OK) return p;

  if ((p = finger.createModel()) != FINGERPRINT_OK) return p;

  if ((p = finger.storeModel(id)) == FINGERPRINT_OK) {
    // memanggil fungsi updateLastInteraction
    updateLastInteraction();
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Sidik Jari");
    lcd.setCursor(0, 1);
    lcd.print("Disimpan");
    myDFPlayer.volume(30);
    myDFPlayer.play(7);
    bot.sendMessage(chatID, "✅ Sidik jari berhasil disimpan.");
  }

  return p;
}

// Fungsi untuk menghapus sidik jari berdasarkan ID
uint8_t deleteFingerprint(uint8_t id) {
  uint8_t p = finger.deleteModel(id);
  if (p == FINGERPRINT_OK) {
    // memanggil fungsi updateLastInteraction
    updateLastInteraction();
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("ID: ");
    lcd.print(id);
    lcd.setCursor(0, 1);
    lcd.print("Di Hapus");
    bot.sendMessage(chatID, "ID " + String(id) + " berhasil dihapus.");
  }
  return p;
}

// Fungsi untuk menghapus semua sidik jari yang tersimpan
bool resetFingerprint() {
  bool success = true;
  for (uint8_t i = 1; i <= 127; i++) {
    uint8_t res = finger.deleteModel(i);
    if (res != FINGERPRINT_OK && res != FINGERPRINT_PACKETRECIEVEERR && res != FINGERPRINT_NOTFOUND) {
      success = false;
    }
  }
  return success;
}

// Fungsi untuk menampilkan ID yang tersimpan
void listStoredFingerprints() {
  String storedFingerprints = "ID Sidik Jari yang Tersimpan: ";
  for (uint8_t i = 1; i <= 127; i++) {
    uint8_t res = finger.loadModel(i);  // Memuat model sidik jari berdasarkan ID
    if (res == FINGERPRINT_OK) {
      storedFingerprints += String(i) + ", ";  // Menambahkan ID ke dalam daftar
    }
  }
  if (storedFingerprints == "ID Sidik Jari yang Tersimpan: ") {
    bot.sendMessage(chatID, "❌ Tidak ada sidik jari tersimpan.");
  } else {
    bot.sendMessage(chatID, storedFingerprints);  // Mengirimkan daftar ID yang tersimpan
  }
}

void autoVerifyFingerprint() {
  static unsigned long lastCheck = 0;
  static unsigned long lastResultTime = 0;
  static bool waitingAfterResult = false;
  static bool fingerPreviouslyDetected = false;
  unsigned long now = millis();

  // ⏱ jeda supaya sensor tidak dipanggil terlalu cepat
  if (waitingAfterResult && now - lastResultTime < 1000) return;
  else if (waitingAfterResult && now - lastResultTime >= 1000) {
    waitingAfterResult = false;
    fingerPreviouslyDetected = false;
  }

  if (now - lastCheck < 30) return;
  lastCheck = now;

  uint8_t p = finger.getImage();
  if (p != FINGERPRINT_OK) return;

  p = finger.image2Tz();
  if (p != FINGERPRINT_OK) return;

  p = finger.fingerSearch();

  // ✅ SIDIK JARI COCOK
  if (p == FINGERPRINT_OK && !fingerPreviouslyDetected) {
    gagalFingerprint = 0; // reset karena berhasil

    myDFPlayer.volume(30);
    myDFPlayer.play(5);
    updateLastInteraction();
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Sidik Jari");
    lcd.setCursor(0, 1);
    lcd.print("Cocok! ID: ");
    lcd.print(finger.fingerID);
    delay(1500);

    nyalakanRelay();  // relay ON lewat sidik jari
    bot.sendMessage(chatID, "✅ Sidik jari cocok! ID: " + String(finger.fingerID));

    fingerPreviouslyDetected = true;
    lastResultTime = now;
    waitingAfterResult = true;
  }

  // ❌ SIDIK JARI TIDAK DIKENALI
  else if (p == FINGERPRINT_NOTFOUND && !fingerPreviouslyDetected) {
    gagalFingerprint++; // counter gagal

    updateLastInteraction();
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Sidik Jari");
    lcd.setCursor(0, 1);
    lcd.print("Tidak Dikenali!");
    myDFPlayer.volume(30);
    myDFPlayer.play(8);
    bot.sendMessage(chatID, "❌ Sidik jari tidak dikenali.");

    // 🚨 Jika gagal >= BATAS_GAGAL → foto & alarm
    if (gagalFingerprint >= BATAS_GAGAL) {
      ESPSerial.println("FOTO3");
      delay(50);
      alarmActive = true;
      lastAlarmPlay = 0;
      fotoSudahDiambil = true;
      bot.sendMessage(chatID, "🚨 Percobaan sidik jari gagal berulang, diduga penyusup!");
      gagalFingerprint = 0; // reset counter
    }

    fingerPreviouslyDetected = true;
    lastResultTime = now;
    waitingAfterResult = true;
  }
}
