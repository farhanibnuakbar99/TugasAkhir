void loop() {
  // Ketika Button di klik
  static bool buttonPressed = false;
  bool buttonState = digitalRead(BUTTON);

  // jika ditekan dan belum pernah tercatat sebagai pressed
  if (buttonState == LOW && !buttonPressed) {
    buttonPressed = true;

    // tombol ditekan → langsung kirim perintah foto
    if (kotakPenuh) {
      myDFPlayer.volume(30);
      myDFPlayer.play(23);
      updateLastInteraction();
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Paket Ditolak!");
      lcd.setCursor(0, 1);
      lcd.print("Kotak Penuh!");
      bot.sendMessage(chatID, "🚫 Kotak penuh! Paket tidak bisa diterima.");
    } else {
      ESPSerial.println("FOTO");  // langsung kirim perintah foto
      delay(50);
    }
  } 
  // reset flag saat tombol dilepas
  else if (buttonState == HIGH && buttonPressed) {
    buttonPressed = false;
  }

  // bool buttonClick = digitalRead(BUTTON);
  // cek perubahan button
  // if (buttonClick != lastReading) {
  //   lastDebounceTime = millis();
  // }

  // // cek stabil lebih dari debouncedelay
  // if ((millis() - lastDebounceTime) > debounceDelay) {
  //   if (buttonClick != lastStableState) {
  //     lastStableState = buttonClick;
  //     // untuk mencegah aksi yang berulang ketika button diklik lama
  //     if (lastStableState == LOW && !buttonHandle) {
  //       buttonHandle = true;
  //       //tombol ditekan saat penuh
  //     if (kotakPenuh) {
  //         myDFPlayer.volume(30);
  //         myDFPlayer.play(16);
  //         updateLastInteraction();
  //         lcd.clear();
  //         lcd.setCursor(0, 0);
  //         lcd.print("Paket Ditolak!");
  //         lcd.setCursor(0, 1);
  //         lcd.print("Kotak Penuh!");
  //         bot.sendMessage(chatID, "🚫 Kotak penuh! Paket tidak bisa diterima.");
  //       }
  //       // button diklik ketika kotak belum penuh
  //       else {
  //         ESPSerial.println("FOTO");
  //         delay(50);
  //         bot.sendMessage(chatID, "📦 Kurir telah datang membawa paket, klik untuk membuka box /BukaPintu");
  //       } 
  //     }
  //     if (lastStableState ==  HIGH) {
  //       buttonHandle = false;
  //     }
  //   }
  // }
  // // menyimpan pembacaan tombol terakhir
  // lastReading = buttonClick;

  // untuk cek perintah telegram
  if (millis() - lastCheck > 2000) {
    int numNewMessages = bot.getUpdates(bot.last_message_received + 1);
    while (numNewMessages) {
      for (int i = 0; i < numNewMessages; i++) {
        String text = bot.messages[i].text;
        String from_name = bot.messages[i].from_name;

        if (text == "/start") {
          String welcome = "Welcome , " + from_name + "\n";
          welcome += "Perintah yang bisa digunakan untuk mengontrol Smart Box\n";
          welcome += "/Photo : mengambil gambar\n";
          welcome += "/PhotoWithFlash : Mengambil gambar dengan flash\n";
          welcome += "/TambahSidikJari : menambahkan sidik jari \n";
          welcome += "/HapusSidikJari : mengahapus sidik jari \n";
          welcome += "/listSidikJari : menampilkan sidik jari yang tersimpan \n";
          welcome += "/resetSidikJari : menghapus semua sidik jari \n";
          welcome += "/BukaPintu : membuka pintu\n";
          welcome += "/KunciPintu : mengunci pintu\n";
          bot.sendMessage(String(chatID), welcome, "");
        } else if (text == "/PhotoWithFlash") {
          ESPSerial.println("FOTO");
          delay(50);
        } else if (text == "/Photo") {
          ESPSerial.println("FOTO2");
          delay(50);
        } else if (text == "/BukaPintu") {
          nyalakanRelay2();
          pesanActive = false;
          bot.sendMessage(String(chatID), "Kunci Pintu Telah Terbuka");
        } else if (text == "/KunciPintu") {
          matikanRelay();
          myDFPlayer.volume(30);
          myDFPlayer.play(13);
          bot.sendMessage(String(chatID), "Kunci Pintu Telah Terkunci");
        } else if (text == "/TambahSidikJari") {
          id = stored_id + 1;
          if (id > 127) id = 1; // Batasi ID sesuai sensor AS608

          uint8_t res = enrollFingerprint(id);  // Mendaftarkan sidik jari baru
          if (res == FINGERPRINT_OK) {
            stored_id = id;
            EEPROM.write(EEPROM_ADDR_ID, stored_id);  // Menyimpan ID ke EEPROM
            EEPROM.commit();  // Menyimpan perubahan ke EEPROM
            
            // memanggil fungsi updateLastInteraction
            updateLastInteraction();
            lcd.clear();
            lcd.setCursor(0, 0);
            lcd.print("Sidik Jari");
            lcd.setCursor(0, 1);
            lcd.print("Ditambahkan");
            bot.sendMessage(chatID, "✅ Sidik jari berhasil didaftarkan!");
          } else {
            // memanggil fungsi updateLastInteraction
            updateLastInteraction();
            lcd.clear();
            lcd.setCursor(0, 0);
            lcd.print("Sidik Jari Gagal");
            lcd.setCursor(0, 1);
            lcd.print("Ditambahkan");

            bot.sendMessage(chatID, "❌ Gagal mendaftarkan sidik jari.");
            // tone(BUZZER_PIN, 300, 300);
          }
        } else if (text == "/HapusSidikJari") {
            id = stored_id;
            if (id == 0) {
              // memanggil fungsi updateLastInteraction
              updateLastInteraction();
              lcd.clear();
              lcd.setCursor(0, 0);
              lcd.print("Tidak Ada");
              lcd.setCursor(0, 1);
              lcd.print("Sidik Jari");
              bot.sendMessage(chatID, "❌ Tidak ada sidik jari tersimpan untuk dihapus.");
            } else {
              uint8_t res = deleteFingerprint(id);  // Menghapus sidik jari berdasarkan ID
              if (res == FINGERPRINT_OK) {
                if (stored_id > 1) {
                  stored_id--;
                } else {
                  stored_id = 0;
                }
                EEPROM.write(EEPROM_ADDR_ID, stored_id);
                EEPROM.commit();
                // memanggil fungsi updateLastInteraction
                updateLastInteraction();
                lcd.clear();
                lcd.setCursor(0, 0);
                lcd.print("Sidik Jari");
                lcd.setCursor(0, 1);
                lcd.print("Dihapus");
                bot.sendMessage(chatID, "✅ Sidik jari terakhir berhasil dihapus.");
                myDFPlayer.volume(30);
                myDFPlayer.play(6);
              } else {
                // memanggil fungsi updateLastInteraction
                updateLastInteraction();
                lcd.clear();
                lcd.setCursor(0, 0);
                lcd.print("Sidik Jari Gagal");
                lcd.setCursor(0, 1);
                lcd.print("Dihapus");
                bot.sendMessage(chatID, "❌ Gagal menghapus sidik jari.");
                // tone(BUZZER_PIN, 300, 300);
              }
            }
          }
          else if (text == "/resetSidikJari") {
            bot.sendMessage(chatID, "Reset semua data sidik jari...");
            if (resetFingerprint()) {  // Menghapus semua data sidik jari yang tersimpan
              stored_id = 0;
              EEPROM.write(EEPROM_ADDR_ID, stored_id);
              EEPROM.commit();
              // memanggil fungsi updateLastInteraction
              updateLastInteraction();
              lcd.clear();
              lcd.setCursor(0, 0);
              lcd.print("Sidik Jari");
              lcd.setCursor(0, 1);
              lcd.print("Direset");
              bot.sendMessage(chatID, "✅ Semua data sidik jari berhasil dihapus.");
              // tone(BUZZER_PIN, 1500, 500);
            } else {
              // memanggil fungsi updateLastInteraction
              updateLastInteraction();
              lcd.clear();
              lcd.setCursor(0, 0);
              lcd.print("Sidik Jari");
              lcd.setCursor(0, 1);
              lcd.print("Gagal Direset");
              bot.sendMessage(chatID, "❌ Gagal menghapus semua data sidik jari.");
              // tone(BUZZER_PIN, 300, 300);
            }
          }
          else if (text == "/listSidikJari") {
            listStoredFingerprints();  // Menampilkan ID yang tersimpan
          }
          else if (text == "/stopAlarm") {
            alarmActive = false;
            myDFPlayer.stop();
            updateLastInteraction();
            lcd.clear();
            lcd.setCursor(0, 0);
            lcd.print("Alarm Dimatikan");
            bot.sendMessage(chatID, "✅ Alarm telah dimatikan.");
          }
          else if (text == "/Abaikan") {
            pesanActive = false;
            myDFPlayer.stop();
            updateLastInteraction();
            lcd.clear();
            lcd.setCursor(0, 0);
            lcd.print("Pesan Diabaikan!");
            bot.sendMessage(chatID, "✅ pesan diabaikan.");
          } 
          else {
            bot.sendMessage(String(chatID), "perintah tidak dikenali");
        }
      }
      numNewMessages = bot.getUpdates(bot.last_message_received + 1);
    }
    lastCheck = millis();
  }

  // komunakasi antara esp32 dan esp32cam
  if (ESPSerial.available()){
    String command = ESPSerial.readStringUntil('\n');
    command.trim(); // utk menghilangkan spasi atau newline

    if (command == "Ambil"){
      // memanggil fungsi updateLastInteraction
      updateLastInteraction();
      lcd.clear();
      lcd.setCursor(3, 0);
      lcd.print("Mengambil");
      lcd.setCursor(5, 1);
      lcd.print("Gambar");
      myDFPlayer.volume(30);
      myDFPlayer.play(20);
    }
    if (command == "Selesai"){
      pesanActive = true;
      lastPesanActive = 0;
      updateLastInteraction();
      lcd.clear();
      lcd.setCursor(5, 0);
      lcd.print("Gambar");
      lcd.setCursor(4 , 1);
      lcd.print("Terkirim");
      myDFPlayer.volume(30);
      myDFPlayer.play(11);
      bot.sendMessage(chatID, "📦 Kurir datang, klik untuk membuka box /BukaPintu & /Abaikan");
    }
    if (command == "Pencuri"){
      updateLastInteraction();
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("!!! PENYUSUP !!!");
      lcd.setCursor(1, 1);
      lcd.print("AKSES DITOLAK!");
      bot.sendMessage(chatID, "🚨 Peringatan! Ada penyusup! klik untuk mematikan alarm /stopAlarm");
    } 
  }
  // untuk sensor infrared
  static bool lastIRState = HIGH;
  int irState = digitalRead(IR_PIN);

  if (lastIRState == HIGH && irState == LOW && !paketTerdeteksi && !kotakPenuh) {
    paketTerdeteksi = true;

    updateLastInteraction();
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Paket Telah");
    lcd.setCursor(0, 1);
    lcd.print("Diletakkan!");

    myDFPlayer.volume(30);
    myDFPlayer.play(16);
    bot.sendMessage(chatID, "📬 Paket telah dimasukkan ke dalam box.");
  }

  // Simpan kondisi terakhir sensor
  lastIRState = irState;

  // Reset flag hanya kalau kotak sudah diambil atau sistem reset
  if (irState == HIGH && kotakPenuh == false) {
    paketTerdeteksi = false;
  }

  // // --- Deteksi paket masuk dengan IR ---
  // if (irState == LOW && paketTerdeteksi == false && kotakPenuh == false) {
  //   paketTerdeteksi = true;
    
  //   updateLastInteraction();
  //   lcd.clear();
  //   lcd.setCursor(0, 0);
  //   lcd.print("Paket Telah");
  //   lcd.setCursor(0, 1);
  //   lcd.print("Diletakkan! ");
  //   delay(500);
  //   myDFPlayer.volume(30);
  //   myDFPlayer.play(16);
  //   bot.sendMessage(chatID, "📬 Paket telah dimasukkan ke dalam box.");
  // }

  // // Reset flag IR kalau sensor sudah HIGH lagi
  // if (irState == HIGH && paketTerdeteksi == true) {
  //   paketTerdeteksi = false;
  // }

  // --- Cek jarak ultrasonic ---
  long jarak = bacaUltrasonic();

  // Jika kotak penuh
  if (jarak > 0 && jarak <= jarakPenuh && kotakPenuh == false) {
    kotakPenuh = true;

    updateLastInteraction();
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Kotak Penuh!");
    lcd.setCursor(0, 1);
    lcd.print("Ambil Paket!");
    bot.sendMessage(chatID, "🚨 Peringatan kotak penuh, segera ambil paketnya!!!");

  }

  // Reset status penuh jika sudah longgar lagi
  if (jarak > jarakPenuh && kotakPenuh == true) {
    kotakPenuh = false;
  }

  delay(200);

  // KODE SENSOR REED SWITCH
  int reedState = digitalRead(REED_PIN);

  // Jika pintu tertutup
  if (reedState == LOW && !doorClosed) {
    doorClosed = true;
    doorClosedTime = millis();
    fotoSudahDiambil = false;
    alarmTriggered = false; // reset alarm pintu lama terbuka
  }

  // Jika pintu terbuka
  if (reedState == HIGH && doorClosed) {
    doorClosed = false;
    doorOpenTime = millis();  // catat kapan mulai terbuka
    alarmTriggered = false;   // reset alarm
    if (RelayStatus) {
      doorEverOpened = true;  // tandai pintu pernah dibuka
      bot.sendMessage(chatID, "🚪 Pintu box terbuka.");
    }
  }

  // 🚨 Alarm → pintu dibuka paksa saat relay OFF
  if (reedState == HIGH && !RelayStatus && !fotoSudahDiambil) {
    delay(2000);  // pastikan pintu benar-benar kebuka
    ESPSerial.println("FOTO3");
    delay(50);
    alarmActive = true;
    lastAlarmPlay = 0;
    fotoSudahDiambil = true;
    bot.sendMessage(chatID, "🚨 Pintu dibuka paksa! Foto diambil.");
  }

  // 🔒 kunci otomatis ketika pintu pernah dibuka
  if (!alarmActive && doorClosed && (millis() - doorClosedTime >= 4000) && RelayStatus && doorEverOpened) {
    matikanRelay();
    updateLastInteraction();
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Pintu");
    lcd.setCursor(0, 1);
    lcd.print("Terkunci!");
    myDFPlayer.volume(30);
    myDFPlayer.play(17);
    bot.sendMessage(chatID, "🔒 Pintu telah terkunci otomatis");
    doorEverOpened = false;
  }

  // ⏱ Kunci otomatis ketika pintu tidak dibuka
  if (RelayStatus && !doorEverOpened && (millis() - relayOnTime >= MAX_RELAY_ON_TIME)) {
    matikanRelay();
    updateLastInteraction();
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Pintu Terkunci");
    lcd.setCursor(0, 1);
    lcd.print("Timeout!");
    myDFPlayer.volume(30);
    myDFPlayer.play(13);
    bot.sendMessage(chatID, "⏱ Pintu telah terkunci otomatis (pintu tidak dibuka).");
  }

  // 🔊 Pesan suara → pintu terlalu lama terbuka
  if (reedState == HIGH) {
    if (!alarmActive && !alarmTriggered && (millis() - doorOpenTime >= MAX_OPEN_TIME)) {
      updateLastInteraction();
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Mohon Tutup");
      lcd.setCursor(0, 1);
      lcd.print("Kembali Pintunya");
      myDFPlayer.volume(30);
      myDFPlayer.play(14);  
      bot.sendMessage(chatID, "⚠️ Pintu terlalu lama terbuka!");
      alarmTriggered = true; // supaya tidak berulang
    }
  }
 
  // ⏱ Tampilkan kembali tulisan default setelah 10 detik tidak ada interaksi
  // 🌙 Tampilkan animasi LCD default kalau sistem idle
  // unsigned long now = millis();
  // if (!alarmActive && (now - lastInteractionTime > LCD_TIMEOUT)) {
  //   // tampil pertama kali kalau belum tampil
  //   if (!lcdDefaultDisplayed) {
  //     showDefaultLCD();
  //     lcdDefaultDisplayed = true;
  //     lastDefaultAnimTime = now;
  //   } 
  //   // tampil ulang setiap 20 detik (LCD_ANIM_INTERVAL)
  //   else if (now - lastDefaultAnimTime > LCD_ANIM_INTERVAL) {
  //     showDefaultLCD();
  //     lastDefaultAnimTime = now;
  //   }
  // }

  if (!alarmActive && !lcdDefaultDisplayed && millis() - lastInteractionTime > LCD_TIMEOUT) {
    showDefaultLCD();
  }

  // alarm aktif
  if (alarmActive) {
  unsigned long now = millis();
    // hanya play lagi jika sudah 8 detik sejak terakhir
    if (now - lastAlarmPlay >= alarmInterval) {
      myDFPlayer.volume(25);
      myDFPlayer.play(15);      // file audio alarm 15.mp3
      lastAlarmPlay = now;      // update waktu terakhir
      bot.sendMessage(chatID, "🚨 Peringatan! Ada penyusup! klik untuk mematikan alarm /stopAlarm");
    }
  }
  // jika button kurir di klik/aktif
  if (pesanActive) {
  unsigned long now = millis();
    // pesan dikirim ulang tiap 2 detik sekali
    if (now - lastPesanActive >= pesanInterval) {
      lastPesanActive = now;      // update waktu terakhir
      bot.sendMessage(chatID, "📦 Kurir datang, klik untuk membuka box /BukaPintu atau klik untuk abaikan pesan /Abaikan");
    }
  }
  // 🔁 Pindai sidik jari terus-menerus
  autoVerifyFingerprint();
}