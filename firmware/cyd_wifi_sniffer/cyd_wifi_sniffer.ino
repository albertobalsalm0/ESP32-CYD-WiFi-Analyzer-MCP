/*
  ESP32 Cheap Yellow Display (CYD) Wi-Fi Sniffer Firmware
  Board: ESP32-2432S028R

  Gerekli Arduino Kütüphaneleri:
  1. TFT_eSPI (Bodmer) - Ekran kontrolü için.
     *ÖNEMLİ*: TFT_eSPI kütüphanesini kurduktan sonra,
  "Arduino/libraries/TFT_eSPI/User_Setup.h" dosyasını CYD pinlerine göre
  düzenlemeniz gerekir. CYD için hazır User_Setup.h dosyasını GitHub'dan
  (witnessmenow/ESP32-Cheap-Yellow-Display) bulabilirsiniz.
  2. ArduinoJson (Benoit Blanchon) - Seri port üzerinden JSON haberleşmesi için.

  RGB LED Pinleri (Active Low - LOW değeri LED'i yakar, HIGH söndürür):
  - Kırmızı LED: GPIO 4
  - Yeşil LED: GPIO 16
  - Mavi LED: GPIO 17

  TFT Arka Işık (Backlight): GPIO 21
*/

#include <ArduinoJson.h>
#include <TFT_eSPI.h> // TFT ekran kütüphanesi
#include <WiFi.h>

// RGB LED Pin tanımlamaları
#define LED_RED 4
#define LED_GREEN 16
#define LED_BLUE 17

// TFT Ekran nesnesi
TFT_eSPI tft = TFT_eSPI();

void setLEDColor(String color) {
  // Active-Low: HIGH = Kapalı, LOW = Açık
  if (color == "red") {
    digitalWrite(LED_RED, LOW);
    digitalWrite(LED_GREEN, HIGH);
    digitalWrite(LED_BLUE, HIGH);
  } else if (color == "green") {
    digitalWrite(LED_RED, HIGH);
    digitalWrite(LED_GREEN, LOW);
    digitalWrite(LED_BLUE, HIGH);
  } else if (color == "yellow") {
    digitalWrite(LED_RED, LOW);
    digitalWrite(LED_GREEN, LOW);
    digitalWrite(LED_BLUE, HIGH);
  } else if (color == "blue") {
    digitalWrite(LED_RED, HIGH);
    digitalWrite(LED_GREEN, HIGH);
    digitalWrite(LED_BLUE, LOW);
  } else { // off
    digitalWrite(LED_RED, HIGH);
    digitalWrite(LED_GREEN, HIGH);
    digitalWrite(LED_BLUE, HIGH);
  }
}

void drawUIBase(String title, uint16_t headerBgColor) {
  tft.fillScreen(TFT_BLACK);

  // Üst Başlık Barı
  tft.fillRect(0, 0, 320, 40, headerBgColor);
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(2);
  tft.setTextDatum(MC_DATUM); // Ortalanmış metin
  tft.drawString(title, 160, 20);

  // Alt Bilgi Barı
  tft.fillRect(0, 215, 320, 25, TFT_DARKGREY);
  tft.setTextColor(TFT_LIGHTGREY);
  tft.setTextSize(1);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("ESP32-CYD WiFi Analyser | LLM Connected", 160, 227);
}

void displayMessage(String title, String msg, String level) {
  uint16_t headerColor = TFT_BLUE;

  if (level == "red") {
    headerColor = TFT_RED;
    setLEDColor("red");
  } else if (level == "yellow") {
    headerColor = TFT_YELLOW;
    setLEDColor("yellow");
  } else if (level == "green") {
    headerColor = TFT_GREEN;
    setLEDColor("green");
  } else {
    setLEDColor("blue");
  }

  drawUIBase(title, headerColor);

  // İçerik Alanı
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(2);
  tft.setTextDatum(TL_DATUM); // Sol-üst hizalama

  // Metni sığdırmak için satırlara bölme (Basit word wrap)
  int y = 60;
  int startIdx = 0;
  int len = msg.length();

  while (startIdx < len && y < 200) {
    String sub = msg.substring(
        startIdx, startIdx + 22); // ~22 karakter satır başına sığar
    tft.drawString(sub, 15, y);
    startIdx += 22;
    y += 25;
  }
}

void setup() {
  // Seri haberleşmeyi başlat
  Serial.begin(115200);
  Serial.setTimeout(100); // Seri okuma zaman aşımını 100ms yap (daha hızlı tepki için)

  // LED pinlerini çıkış olarak ayarla ve söndür
  pinMode(LED_RED, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_BLUE, OUTPUT);
  setLEDColor("off");

  // Ekranı başlat
  tft.init();
  tft.setRotation(1); // Yatay mod (320x240)

  // Ekran arka ışığını aç (CYD'de GPIO 21 arka ışıktır)
  pinMode(21, OUTPUT);
  digitalWrite(21, HIGH);

  // Başlangıç Ekranı
  displayMessage("SISTEM HAZIR", "Bilgisayar baglantisi bekleniyor...", "blue");

  // Hazır olduğumuzu bildiren JSON gönder
  #if ARDUINOJSON_VERSION_MAJOR >= 7
    JsonDocument doc;
  #else
    StaticJsonDocument<128> doc;
  #endif
  doc["status"] = "ready";
  doc["device"] = "ESP32-CYD-Sniffer";
  serializeJson(doc, Serial);
  Serial.println();
}

void runWiFiScan() {
  displayMessage("TARAMA YAPILIYOR",
                 "WiFi aglari taraniyor. Lutfen bekleyin...", "yellow");

  // Wi-Fi istasyon modunu ayarla ve bağlantıyı kes
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(100);

  int n = WiFi.scanNetworks();

  // JSON belgesi oluştur
  #if ARDUINOJSON_VERSION_MAJOR >= 7
    JsonDocument doc;
  #else
    DynamicJsonDocument doc(8192);
  #endif
  doc["status"] = "scan_results";
  JsonArray array = doc["networks"].to<JsonArray>();

  for (int i = 0; i < n; ++i) {
    JsonObject net = array.add<JsonObject>();
    net["ssid"] = WiFi.SSID(i);
    net["rssi"] = WiFi.RSSI(i);
    net["channel"] = WiFi.channel(i);

    // Şifreleme türünü oku
    String encType = "";
    switch (WiFi.encryptionType(i)) {
    case WIFI_AUTH_OPEN:
      encType = "OPEN";
      break;
    case WIFI_AUTH_WEP:
      encType = "WEP";
      break;
    case WIFI_AUTH_WPA_PSK:
      encType = "WPA_PSK";
      break;
    case WIFI_AUTH_WPA2_PSK:
      encType = "WPA2_PSK";
      break;
    case WIFI_AUTH_WPA_WPA2_PSK:
      encType = "WPA_WPA2_PSK";
      break;
    case WIFI_AUTH_WPA2_ENTERPRISE:
      encType = "WPA2_ENTERPRISE";
      break;
    default:
      encType = "UNKNOWN";
      break;
    }
    net["encryption"] = encType;
    net["bssid"] = WiFi.BSSIDstr(i);
  }

  // Sonuçları seri porttan gönder
  serializeJson(doc, Serial);
  Serial.println(); // Satır sonu işareti

  // Ekranda özet göster
  String summary = "Tarama tamamlandi.\n" + String(n) + " ag bulundu.";
  displayMessage("TARAMA TAMAM", summary, "green");
}

void loop() {
  // Seri porttan gelen komutları oku
  if (Serial.available() > 0) {
    String input = Serial.readStringUntil('\n');
    input.trim();
    if (input.length() > 0) {
      #if ARDUINOJSON_VERSION_MAJOR >= 7
        JsonDocument doc;
      #else
        StaticJsonDocument<512> doc;
      #endif
      DeserializationError error = deserializeJson(doc, input);

      if (!error) {
        String cmd = doc["cmd"];

        if (cmd == "scan") {
          runWiFiScan();
        } else if (cmd == "alert") {
          String text = doc["text"];
          String level = doc["level"];
          String title = doc["title"] | "GUVENLIK UYARISI";
          displayMessage(title, text, level);

          // Yanıt gönder
          #if ARDUINOJSON_VERSION_MAJOR >= 7
            JsonDocument reply;
          #else
            StaticJsonDocument<128> reply;
          #endif
          reply["status"] = "alert_shown";
          serializeJson(reply, Serial);
          Serial.println();
        }
      }
    }
  }
  delay(50);
}
