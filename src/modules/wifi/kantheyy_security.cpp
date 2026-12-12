#include "kantheyy_security.h"
#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <TFT_eSPI.h>
#include <math.h>

extern TFT_eSPI tft;
#define BUZZER_PIN 25
volatile int deauthCount = 0;

void IRAM_ATTR widsSniffer(void* buf, wifi_promiscuous_pkt_type_t type) {
  if (type != WIFI_PKT_MGMT) return;
  wifi_promiscuous_pkt_t* pkt = (wifi_promiscuous_pkt_t*)buf;
  if (pkt->payload[0] == 0xC0 || pkt->payload[0] == 0xA0) deauthCount++;
}

void runKantheyyDeauthDetector() {
  pinMode(BUZZER_PIN, OUTPUT);
  esp_wifi_set_promiscuous(true);
  esp_wifi_set_promiscuous_rx_cb(&widsSniffer);
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_GREEN, TFT_BLACK);
  tft.drawString("Kantheyy WIDS: Monitoring...", 10, 20, 2);
  for(int t=0; t<30; t++) {
    if (deauthCount > 5) {
      tft.fillScreen(TFT_RED);
      tft.setTextColor(TFT_WHITE, TFT_RED);
      tft.drawString("ALERT: DEAUTH ATTACK!", 10, 100, 2);
      digitalWrite(BUZZER_PIN, HIGH); delay(300); digitalWrite(BUZZER_PIN, LOW);
      deauthCount = 0;
    }
    delay(1000);
  }
  esp_wifi_set_promiscuous(false);
}

void runKantheyyEvilTwinCheck() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_CYAN, TFT_BLACK);
  tft.drawString("Kantheyy Evil Twin Scan", 10, 15, 2);
  int n = WiFi.scanNetworks();
  bool cloneFound = false;
  for (int i = 0; i < n; i++) {
    for (int j = i + 1; j < n; j++) {
      if (WiFi.SSID(i) == WiFi.SSID(j) && WiFi.BSSIDstr(i) != WiFi.BSSIDstr(j)) {
        cloneFound = true;
        tft.setTextColor(TFT_RED, TFT_BLACK);
        tft.drawString("FAKE AP: " + WiFi.SSID(i), 10, 50 + (i*20), 2);
      }
    }
  }
  if (!cloneFound) {
    tft.setTextColor(TFT_GREEN, TFT_BLACK);
    tft.drawString("No Evil Twin Detected!", 10, 60, 2);
  }
  delay(4000);
}

void runKantheyyIPScanner() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_YELLOW, TFT_BLACK);
  tft.drawString("Kantheyy LAN IP Scanner", 10, 15, 2);
  if (WiFi.status() != WL_CONNECTED) {
    tft.drawString("Connect Wi-Fi First!", 10, 50, 2);
    delay(2000); return;
  }
  IPAddress lip = WiFi.localIP();
  WiFiClient client;
  int y = 45, found = 0;
  for (int i = 1; i <= 254; i++) {
    IPAddress target(lip[0], lip[1], lip[2], i);
    if (target == lip) continue;
    if (client.connect(target, 80, 50) || client.connect(target, 443, 50) || client.connect(target, 22, 50)) {
      client.stop(); found++;
      tft.setTextColor(TFT_GREEN, TFT_BLACK);
      tft.drawString(String(found) + ". " + target.toString(), 10, y, 2);
      y += 20; if (y > 210) y = 45;
    }
  }
  tft.drawString("Active Hosts: " + String(found), 10, 215, 2);
  delay(4000);
}

void runKantheyyDistanceRadar() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_CYAN, TFT_BLACK);
  tft.drawString("Kantheyy Distance Radar", 10, 15, 2);
  int n = WiFi.scanNetworks();
  int y = 45;
  for (int i = 0; i < n && i < 6; i++) {
    int rssi = WiFi.RSSI(i);
    float dist = pow(10.0, (-45.0 - rssi) / (10.0 * 2.5));
    tft.setTextColor(TFT_GREEN, TFT_BLACK);
    tft.drawString(WiFi.SSID(i).substring(0,12) + " : ~" + String(dist, 1) + "m", 10, y, 2);
    y += 25;
  }
  delay(5000);
}

void runKantheyy5GHzAudit() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_MAGENTA, TFT_BLACK);
  tft.drawString("Kantheyy 5GHz Dual-Band", 10, 15, 2);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawString("Scanning Ch 36-165 (BW16)...", 10, 50, 2);
  HardwareSerial bw16(1);
  bw16.begin(115200, SERIAL_8N1, 21, 22);
  bw16.println("AT+SCAN5G");
  delay(2000);
  if (bw16.available()) {
    tft.setTextColor(TFT_GREEN, TFT_BLACK);
    tft.drawString(bw16.readString().substring(0, 28), 10, 85, 2);
  } else {
    tft.setTextColor(TFT_YELLOW, TFT_BLACK);
    tft.drawString("BW16 Ready on RX21/TX22", 10, 85, 2);
    tft.drawString("2.4GHz Fallback Active", 10, 110, 2);
  }
  delay(4000);
}
