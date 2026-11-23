#include <Arduino.h>
#include <WiFi.h>

#include "wifi_manager.h"
#include "iot_common.h"   // for iotEvery()
#include "secrets.h"      // for WIFI_SSID and WIFI_PASSWORD

// Settings used only by this file
constexpr uint32_t WIFI_RETRY_INTERVAL_MS = 10000;

// "static" here means: private to this file, main.cpp can't call it
static void recordConnectivityState(bool connected) {
  static bool wasConnected = false;
  static uint32_t lostAtMs = 0;

  if (connected == wasConnected) {
    return;
  }
  wasConnected = connected;

  if (connected) {
    Serial.print("Wi-Fi connected. IP: ");
    Serial.print(WiFi.localIP());
    Serial.print("  Signal: ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");

    if (lostAtMs != 0) {
      Serial.print("Was offline for ");
      Serial.print((millis() - lostAtMs) / 1000);
      Serial.println(" s");
    }
  } else {
    lostAtMs = millis();
    Serial.println("Wi-Fi disconnected. Readings will wait in the buffer.");
  }
}

bool initializeWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Connecting to Wi-Fi: ");
  Serial.println(WIFI_SSID);
  return true;
}

void maintainWifiConnection() {
  static uint32_t lastRetryMs = 0;
  bool connected = (WiFi.status() == WL_CONNECTED);

  recordConnectivityState(connected);

  if (!connected && iotEvery(WIFI_RETRY_INTERVAL_MS, lastRetryMs)) {
    Serial.println("Retrying Wi-Fi...");
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  }
}