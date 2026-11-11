#include <Arduino.h>
#include "temp_sensor.h"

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
  initializeTemperatureSensor();
  calibrateTemperatureSensor(22.0F); 
  delay(500);  
  
  // TODO: Initialize the temperature sensor, persistent storage, alarm, and
  // watchdog, then start Wi-Fi and MQTT connection management.
}

void loop() {
  // TODO: Sample temperature on TEMPERATURE_SAMPLE_INTERVAL_MS, buffer every
  // reading, update the local alarm, and publish readings/heartbeats when
  // MQTT is available. Keep this loop non-blocking and feed the watchdog.

  static uint32_t lastSampleMs = 0;

  if (iotEvery(TEMPERATURE_SAMPLE_INTERVAL_MS, lastSampleMs)) {
    TemperatureReading reading;
    if (readTemperatureC(reading.temperatureC)) {
      reading.timestampMs = millis();
    }
    if(readTemperatureC(reading.temperatureC)) {
      Serial.print("Temperature: ");
      Serial.print(reading.temperatureC);
      Serial.println(" C");
    } else {
      Serial.println("Temperature read failed");
    }
  }
}
