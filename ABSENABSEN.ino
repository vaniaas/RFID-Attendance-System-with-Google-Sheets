#include <WiFi.h>
#include <HTTPClient.h>
#include <SPI.h>
#include <MFRC522.h>
#include <WiFiClientSecure.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define SS_PIN 5
#define RST_PIN 4

MFRC522 rfid(SS_PIN, RST_PIN);
LiquidCrystal_I2C lcd(0x27, 16, 2);

const char* ssid = "username";
const char* password = "password";

String GAS_URL = "url";

const unsigned long DISPLAY_HOLD_MS = 2500;
const unsigned long DOUBLE_TAP_GUARD_MS = 2000;

void lcdPrintPadded(uint8_t col, uint8_t row, const String &text) {
  String out = text;
  if (out.length() > 16) out = out.substring(0, 16);
  lcd.setCursor(col, row);
  lcd.print(out);
  if (out.length() < 16) {
    for (uint8_t i = out.length(); i < 16; i++) lcd.print(" ");
  }
}

void lcdShow2Lines(const String &line1, const String &line2) {
  lcdPrintPadded(0, 0, line1);
  lcdPrintPadded(0, 1, line2);
}

void showIdle() {
  lcdShow2Lines("Sistem Absensi", "Tap kartu...");
}

void showWiFiConnecting() {
  lcdShow2Lines("WiFi", "Menghubungkan");
}

void showWiFiConnected() {
  lcdShow2Lines("WiFi", "Tersambung");
}

void showSending() {
  lcdShow2Lines("Mengirim data", "Mohon tunggu");
}

void showUnknownCard() {
  lcdShow2Lines("Kartu tidak", "dikenal");
}

void showSendFailed() {
  lcdShow2Lines("Gagal kirim", "Coba ulang");
}

void setup() {
  Serial.begin(115200);
  SPI.begin(18, 19, 23, 5);
  rfid.PCD_Init();

  lcd.init();
  lcd.backlight();
  showIdle();

  WiFi.begin(ssid, password);
  Serial.print("Connecting WiFi");
  showWiFiConnecting();
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected!");
  showWiFiConnected();
  delay(DISPLAY_HOLD_MS);
  showIdle();
}

void kirimKeSheet(String uid) {
  WiFiClientSecure client;
  client.setInsecure(); 

  HTTPClient https;

  String status = "HADIR";
  String url = GAS_URL + "?uid=" + uid + "&status=" + status;

  Serial.println("Menghubungi server Google...");
  Serial.println("URL: " + url);

  if (https.begin(client, url)) {
    https.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

    int httpCode = https.GET();

    Serial.print("HTTP Code: ");
    Serial.println(httpCode);

    if (httpCode > 0) {
      String payload = https.getString();
      Serial.println("Response: " + payload);
      if (httpCode == 200 && payload.length() > 0) {
        Serial.println("Data berhasil dikirim ke Google Sheets!");
        // Display name on LCD if response contains name
        if (payload != "Tidak dikenal") {
          lcdShow2Lines("Selamat datang", payload);
          delay(DISPLAY_HOLD_MS);
        } else {
          showUnknownCard();
          delay(DISPLAY_HOLD_MS);
        }
      } else {
        Serial.println("Gagal mengirim data, periksa response.");
        showSendFailed();
        delay(DISPLAY_HOLD_MS);
      }
    } else {
      Serial.println("HTTP request gagal.");
      showSendFailed();
      delay(DISPLAY_HOLD_MS);
    }

    https.end();
  } else {
    Serial.println("HTTPS gagal connect");
    showSendFailed();
    delay(DISPLAY_HOLD_MS);
  }
}

void loop() {
  if (!rfid.PICC_IsNewCardPresent()) return;
  if (!rfid.PICC_ReadCardSerial()) return;

  String uidStr = "";

  for (byte i = 0; i < rfid.uid.size; i++) {
    if (rfid.uid.uidByte[i] < 0x10) uidStr += "0";
    uidStr += String(rfid.uid.uidByte[i], HEX);
  }

  uidStr.toUpperCase();

  Serial.println("--------------------");
  Serial.println("UID: " + uidStr);
  Serial.println("Mengirim ke Google Sheet...");

  showSending();

  kirimKeSheet(uidStr);

  delay(DOUBLE_TAP_GUARD_MS);  
  rfid.PICC_HaltA();
  showIdle();
}
