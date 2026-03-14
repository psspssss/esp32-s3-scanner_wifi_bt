#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include <WiFi.h>
#include <BLEDevice.h>
#include <BLEScan.h>

// Écran ST7789V
Arduino_DataBus *bus = new Arduino_HWSPI(8, 10, 12, 11, -1);
Arduino_GFX *gfx = new Arduino_ST7789(bus, 9, 0, true, 240, 320);

BLEScan *pBLEScan;
int pageCourante = 0;  // 0 = WiFi, 1 = Bluetooth

// ─────────────────────────────────────────
// Affiche le titre et la ligne de séparation
// ─────────────────────────────────────────
void afficherTitre(String titre, uint16_t couleur) {
  gfx->fillScreen(0x0000);
  gfx->setTextColor(couleur);
  gfx->setTextSize(2);
  gfx->setCursor(10, 10);
  gfx->println(titre);
  gfx->drawFastHLine(0, 35, 240, 0xFFFF);
}

// ─────────────────────────────────────────
// Page WiFi
// ─────────────────────────────────────────
void pageWifi() {
  afficherTitre("Scanner WiFi", 0x07E0);

  gfx->setTextColor(0xFFFF);
  gfx->setTextSize(1);
  gfx->setCursor(10, 45);
  gfx->println("Scan en cours...");

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(100);

  int n = WiFi.scanNetworks();

  afficherTitre("Scanner WiFi", 0x07E0);

  if (n == 0) {
    gfx->setTextColor(0xF800);
    gfx->setTextSize(1);
    gfx->setCursor(10, 50);
    gfx->println("Aucun réseau trouvé");
  } else {
    gfx->setTextSize(1);
    int y = 45;

    for (int i = 0; i < n && y < 300; i++) {
      String ssid = WiFi.SSID(i);
      if (ssid.length() == 0) ssid = "(cache)";
      int rssi = WiFi.RSSI(i);

      uint16_t color;
      if (rssi >= -60)      color = 0x07E0;
      else if (rssi >= -75) color = 0xFFE0;
      else                  color = 0xF800;

      gfx->setTextColor(color);
      gfx->setCursor(10, y);
      gfx->print(i + 1);
      gfx->print(". ");
      gfx->println(ssid);

      gfx->setTextColor(0xC618);
      gfx->setCursor(10, y + 10);
      gfx->print("   ");
      gfx->print(rssi);
      gfx->println(" dBm");

      y += 25;
    }
  }

  WiFi.scanDelete();
}

// ─────────────────────────────────────────
// Page Bluetooth
// ─────────────────────────────────────────
void pageBluetooth() {
  afficherTitre("Scanner BT", 0x001F);

  gfx->setTextColor(0xFFFF);
  gfx->setTextSize(1);
  gfx->setCursor(10, 45);
  gfx->println("Scan en cours...");

  BLEScanResults *results = pBLEScan->start(5, false);
  int n = results->getCount();

  afficherTitre("Scanner BT", 0x001F);

  if (n == 0) {
    gfx->setTextColor(0xF800);
    gfx->setTextSize(1);
    gfx->setCursor(10, 50);
    gfx->println("Aucun appareil trouvé");
  } else {
    gfx->setTextSize(1);
    int y = 45;

    for (int i = 0; i < n && y < 300; i++) {
      BLEAdvertisedDevice device = results->getDevice(i);

      String nom = device.getName().c_str();
      if (nom.length() == 0) nom = "(inconnu)";

      int rssi = device.getRSSI();

      uint16_t color;
      if (rssi >= -60)      color = 0x07E0;
      else if (rssi >= -75) color = 0xFFE0;
      else                  color = 0xF800;

      gfx->setTextColor(color);
      gfx->setCursor(10, y);
      gfx->print(i + 1);
      gfx->print(". ");
      gfx->println(nom);

      gfx->setTextColor(0xC618);
      gfx->setCursor(10, y + 10);
      gfx->print("   ");
      gfx->print(rssi);
      gfx->println(" dBm");

      y += 25;
    }
  }

  pBLEScan->clearResults();
}

// ─────────────────────────────────────────
void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("=== BOOT OK ===");

  gfx->begin();
  gfx->fillScreen(0x0000);

  // Init Bluetooth
  BLEDevice::init("ESP32-S3-Scanner");
  pBLEScan = BLEDevice::getScan();
  pBLEScan->setActiveScan(true);
  pBLEScan->setInterval(100);
  pBLEScan->setWindow(99);
}

void loop() {
  if (pageCourante == 0) {
    pageWifi();
    pageCourante = 1;
  } else {
    pageBluetooth();
    pageCourante = 0;
  }

  delay(10000);  // 10 secondes par page
}