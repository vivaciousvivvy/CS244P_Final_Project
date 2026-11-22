#include <Arduino.h>
#include "temp_sensor.h"
#include "wifi_manager.h"
#include "mqtt_manager.h"
#include "cabinet_types.h"
#include "iot_common.h"

constexpr float CABINET_TEMPERATURE_LIMIT_C = 40.0F;
constexpr uint32_t TEMPERATURE_SAMPLE_INTERVAL_MS = 10000;
constexpr uint32_t HEARTBEAT_INTERVAL_MS = 60000;



// Persistent buffering for readings that cannot be sent
bool initializeReadingStorage();
bool bufferReading(const TemperatureReading& reading);
bool peekOldestBufferedReading(TemperatureReading& reading);
bool removeOldestBufferedReading();
bool bufferConnectivityGap(const ConnectivityGap& gap);

// Wi-Fi and MQTT connectivity
void publishBufferedReadings();

// Local alarm and device health
void updateOvertemperatureAlarm(float temperatureC);
void initializeWatchdog();
void feedWatchdog();

// Application lifecycle
void setup();
void loop();

// Serial commands (type in the monitor, press Enter):
//   cal <referenceC>   calibrate against a reference thermometer, e.g. "cal 23.4"
//   cal clear          reset the calibration offset to 0
void handleSerialCommand(const char* line) {
  if (strcmp(line, "cal clear") == 0) {
    clearTemperatureCalibration();
    return;
  }

  float referenceC = 0.0F;
  if (sscanf(line, "cal %f", &referenceC) == 1) {
    if (!calibrateTemperatureSensor(referenceC)) {
      Serial.println("Calibration not applied");
    }
    return;
  }

  Serial.println("Unknown command. Try: cal <referenceC> | cal clear");
}

// Non-blocking: collects characters until a newline, then runs the command.
void pollSerialCommands() {
  static char buffer[32];
  static size_t length = 0;

  while (Serial.available() > 0) {
    const char c = static_cast<char>(Serial.read());
    if (c == '\r') {
      continue;
    }
    if (c == '\n') {
      buffer[length] = '\0';
      if (length > 0) {
        handleSerialCommand(buffer);
      }
      length = 0;
    } else if (length < sizeof(buffer) - 1) {
      buffer[length++] = c;
    }
  }
}

void setup() {
  iotStartSerial("CabinetGuard");
  iotPrintDeviceId();
  // Loads the saved calibration offset from flash. Calibration itself is only
  // done on demand via the "cal" serial command, never automatically at boot.
  initializeTemperatureSensor();
  initializeWifi();
  initializeMqtt();

  // TODO: Initialize the temperature sensor, persistent storage, alarm, and
  // watchdog, then start Wi-Fi and MQTT connection management.
}

void loop() {
  // TODO: Sample temperature on TEMPERATURE_SAMPLE_INTERVAL_MS, buffer every
  // reading, update the local alarm, and publish readings/heartbeats when
  // MQTT is available. Keep this loop non-blocking and feed the watchdog.
  maintainWifiConnection();
  maintainMqttConnection();
  pollSerialCommands();

  static uint32_t lastSampleMs = 0;

  if (iotEvery(TEMPERATURE_SAMPLE_INTERVAL_MS, lastSampleMs)) {
    // Read once so the value and timestamp always describe the same sample.
    TemperatureReading reading{};
    if (readTemperatureC(reading.temperatureC)) {
      reading.timestampMs = millis();
      Serial.print("Temperature: ");
      Serial.print(reading.temperatureC);
      Serial.println(" C");
      if (publishReading(reading)) {
        Serial.println("  -> sent to MQTT");
      } else {
        Serial.println("  -> NOT sent (offline)");
      }
    } else {
      Serial.println("Temperature read failed");
    }
  }
  static uint32_t lastHeartbeatMs = 0;
  if (isMqttConnected() && iotEvery(HEARTBEAT_INTERVAL_MS, lastHeartbeatMs)) {
    publishHeartbeat();
  }
}
