#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>

#include "mqtt_manager.h"
#include "iot_common.h"   // for iotEvery()
#include "secrets.h"      // MQTT_HOST, MQTT_PORT, username, password, CA cert

constexpr uint32_t MQTT_RETRY_INTERVAL_MS = 5000;

// "static" = private to this file. main.cpp only uses the functions in the header.
static WiFiClientSecure secureClient;
static PubSubClient mqttClient(secureClient);

static char deviceId[9];
static char mqttClientId[32];
static char temperatureTopic[64];
static char heartbeatTopic[64];
static char statusTopic[64];

bool initializeMqtt() {
  // Unique ID from the chip, so every board has its own client ID and topics.
  // EMQX disconnects the older device if two use the same client ID.
  uint64_t chipId = ESP.getEfuseMac();
  snprintf(deviceId, sizeof(deviceId), "%08lX", (unsigned long)(chipId & 0xFFFFFFFF));

  snprintf(mqttClientId, sizeof(mqttClientId), "cabinetguard-%s", deviceId);
  snprintf(temperatureTopic, sizeof(temperatureTopic), "cabinetguard/%s/reading", deviceId);
  snprintf(heartbeatTopic, sizeof(heartbeatTopic), "cabinetguard/%s/heartbeat", deviceId);
  snprintf(statusTopic, sizeof(statusTopic), "cabinetguard/%s/status", deviceId);

  secureClient.setCACert(MQTT_CA_CERT);   // only trust EMQX's certificate

  mqttClient.setServer(MQTT_HOST, MQTT_PORT);
  mqttClient.setKeepAlive(30);
  mqttClient.setBufferSize(512);

  Serial.print("MQTT client ID: ");
  Serial.println(mqttClientId);
  Serial.print("Publishing to: ");
  Serial.println(temperatureTopic);
  return true;
}

bool isMqttConnected() {
  return mqttClient.connected();
}

void maintainMqttConnection() {
  if (WiFi.status() != WL_CONNECTED) {
    return;                         // no Wi-Fi, don't try
  }

  if (mqttClient.connected()) {
    mqttClient.loop();              // keeps the connection alive
    return;
  }

  static uint32_t lastAttemptMs = 0;
  if (!iotEvery(MQTT_RETRY_INTERVAL_MS, lastAttemptMs)) {
    return;                         // wait 5 s between attempts
  }

  Serial.print("Connecting to EMQX at ");
  Serial.print(MQTT_HOST);
  Serial.println("...");

  // Last will: if the board vanishes, EMQX publishes "offline" (retained).
  bool ok = mqttClient.connect(mqttClientId,
                               MQTT_USERNAME, MQTT_PASSWORD,
                               statusTopic, 1, true, "offline");

  if (ok) {
    Serial.println("MQTT connected");
    mqttClient.publish(statusTopic, "online", true);
    publishHeartbeat();
  } else {
    Serial.print("MQTT failed, state: ");
    Serial.println(mqttClient.state());

    char tlsError[100];
    if (secureClient.lastError(tlsError, sizeof(tlsError)) != 0) {
      Serial.print("TLS error: ");
      Serial.println(tlsError);
    }
  }
}

bool publishReading(const TemperatureReading& reading) {
  if (!mqttClient.connected()) {
    return false;
  }

  char payload[96];
  snprintf(payload, sizeof(payload),
           "{\"tempC\":%.2f,\"uptimeMs\":%lu}",
           reading.temperatureC,
           (unsigned long)reading.timestampMs);

  return mqttClient.publish(temperatureTopic, payload);
}

bool publishHeartbeat() {
  if (!mqttClient.connected()) {
    return false;
  }

  char payload[96];
  snprintf(payload, sizeof(payload),
           "{\"uptimeMs\":%lu,\"rssi\":%d}",
           (unsigned long)millis(),
           WiFi.RSSI());

  return mqttClient.publish(heartbeatTopic, payload);
}