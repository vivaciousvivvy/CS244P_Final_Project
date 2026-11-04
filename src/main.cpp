#include <Arduino.h>

#include "iot_common.h"
constexpr float CABINET_TEMPERATURE_LIMIT_C = 40.0F;
constexpr uint32_t TEMPERATURE_SAMPLE_INTERVAL_MS = 10000;
constexpr uint32_t HEARTBEAT_INTERVAL_MS = 60000;

struct TemperatureReading {
  float temperatureC;
  uint32_t timestampMs;
};

struct ConnectivityGap {
  uint64_t startedAtEpochSeconds;
  uint64_t endedAtEpochSeconds;
};

// Sensor and calibration
bool initializeTemperatureSensor();
bool readTemperatureC(float& temperatureC);
bool calibrateTemperatureSensor(float referenceTemperatureC);

// Persistent buffering for readings that cannot be sent
bool initializeReadingStorage();
bool bufferReading(const TemperatureReading& reading);
bool peekOldestBufferedReading(TemperatureReading& reading);
bool removeOldestBufferedReading();
bool bufferConnectivityGap(const ConnectivityGap& gap);

// Wi-Fi and MQTT connectivity
bool initializeWifi();
void maintainWifiConnection();
void recordConnectivityState(bool connected);
bool initializeMqtt();
void maintainMqttConnection();
bool publishReading(const TemperatureReading& reading);
bool publishHeartbeat();
void publishBufferedReadings();

// Local alarm and device health
void updateOvertemperatureAlarm(float temperatureC);
void initializeWatchdog();
void feedWatchdog();

// Application lifecycle
void setup();
void loop();

void setup() {
  iotStartSerial("CabinetGuard");
  iotPrintDeviceId();

  // TODO: Initialize the temperature sensor, persistent storage, alarm, and
  // watchdog, then start Wi-Fi and MQTT connection management.
}

void loop() {
  // TODO: Sample temperature on TEMPERATURE_SAMPLE_INTERVAL_MS, buffer every
  // reading, update the local alarm, and publish readings/heartbeats when
  // MQTT is available. Keep this loop non-blocking and feed the watchdog.
}
