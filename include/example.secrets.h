#pragma once

// Template for the Wi-Fi and MQTT credentials used by the firmware.

#include <Arduino.h>

// Wi-Fi (2.4 GHz only, no campus login networks)
constexpr char WIFI_SSID[] = "YOUR_WIFI_NAME";
constexpr char WIFI_PASSWORD[] = "YOUR_WIFI_PASSWORD";

// EMQX Cloud: copy from your deployment's Overview page
constexpr char MQTT_HOST[] = "";
constexpr uint16_t MQTT_PORT = 8883;

// EMQX Cloud: Access Control > Authentication
constexpr char MQTT_USERNAME[] = "";
constexpr char MQTT_PASSWORD[] = "";

// EMQX Cloud: CA certificate from the Overview page.
// Paste the WHOLE file between the two EOF lines, including the
// BEGIN CERTIFICATE and END CERTIFICATE lines.
static const char MQTT_CA_CERT[] = R"EOF(
-----BEGIN CERTIFICATE-----
-----END CERTIFICATE-----
)EOF";