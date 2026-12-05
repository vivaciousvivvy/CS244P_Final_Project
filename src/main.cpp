#include <Arduino.h>
#include "temp_sensor.h"
#include "wifi_manager.h"
#include "mqtt_manager.h"
#include "cabinet_types.h"
#include "iot_common.h"
#include "iot_display.h"
#include "iot_pins.h"

// The ESP32 ADC is 12-bit (0-4095). The mapped output uses half-degree steps:
// 100 steps equals a 0-50 C temperature range.
constexpr long POTENTIOMETER_ADC_MAX_VALUE = 4095L;
constexpr long POTENTIOMETER_MAX_HALF_DEGREE_STEPS = 100L;
constexpr uint16_t OVER_TEMPERATURE_BUZZER_FREQUENCY_HZ = 2000;
constexpr uint8_t BUZZER_LEDC_CHANNEL = 0;
constexpr uint8_t BUZZER_LEDC_RESOLUTION_BITS = 8;
constexpr uint32_t TEMPERATURE_SAMPLE_INTERVAL_MS = 10000;
constexpr uint32_t HEARTBEAT_INTERVAL_MS = 60000;
constexpr uint32_t OLED_REFRESH_INTERVAL_MS = 250;
constexpr uint32_t BUTTON_DEBOUNCE_INTERVAL_MS = 35;

bool oledReady = false;
float cabinetTemperatureLimitC = 0.0F;
bool temperatureLimitConfigured = false;
bool temperatureLimitAdjusting = true;

struct ButtonState {
  uint8_t pin;
  // Buttons use INPUT_PULLUP, so LOW means pressed.
  bool stableState;
  bool lastReading;
  uint32_t lastChangeMs;
};

ButtonState button1State{IoTPins::BUTTON_1, HIGH, HIGH, 0};
ButtonState button2State{IoTPins::BUTTON_2, HIGH, HIGH, 0};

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
bool pollButtonPressed(ButtonState& button);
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
// Used to process commands from the serial monitor.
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
  pinMode(IoTPins::LED_1, OUTPUT);
  pinMode(IoTPins::LED_3, OUTPUT);
  pinMode(IoTPins::BUTTON_1, INPUT_PULLUP);
  pinMode(IoTPins::BUTTON_2, INPUT_PULLUP);
  analogReadResolution(12);
  digitalWrite(IoTPins::LED_1, LOW);
  digitalWrite(IoTPins::LED_3, LOW);
  ledcSetup(BUZZER_LEDC_CHANNEL, OVER_TEMPERATURE_BUZZER_FREQUENCY_HZ,
            BUZZER_LEDC_RESOLUTION_BITS);
  ledcAttachPin(IoTPins::BUZZER, BUZZER_LEDC_CHANNEL);
  ledcWriteTone(BUZZER_LEDC_CHANNEL, 0);
  iotInitSPI();
  oledReady = iotInitDisplay();
  // Loads the saved calibration offset from flash. Calibration itself is only
  // done on demand via the "cal" serial command, never automatically at boot.
  initializeTemperatureSensor();
  initializeWifi();
  initializeMqtt();

  // TODO: Initialize persistent storage and watchdog.
}

void loop() {
  // Service network and serial work every pass; sensor and display updates are
  // scheduled below so the button controls remain responsive.
  maintainWifiConnection();
  maintainMqttConnection();
  pollSerialCommands();

  static float latestTemperatureC = 0.0F;
  static bool haveTemperature = false;
  static uint32_t lastOledRefreshMs = 0;
  static uint32_t lastSampleMs = 0;

  // Startup requires a selection. Button 1 re-enters this mode and clears the
  // old limit; Button 2 accepts the current potentiometer position.
  const bool resetLimitPressed = pollButtonPressed(button1State);
  const bool confirmLimitPressed = pollButtonPressed(button2State);
  if (resetLimitPressed) {
    cabinetTemperatureLimitC = 0.0F;
    temperatureLimitConfigured = false;
    temperatureLimitAdjusting = true;
    updateOvertemperatureAlarm(latestTemperatureC);
    Serial.println("Temperature limit reset; adjust with potentiometer and press Button 2");
  }

  if (temperatureLimitAdjusting) {
    // Keep the displayed preview in 0.5 C increments while the knob moves.
    const long halfDegreeSteps =
        map(analogRead(IoTPins::POT_ADC), 0L, POTENTIOMETER_ADC_MAX_VALUE,
            0L, POTENTIOMETER_MAX_HALF_DEGREE_STEPS);
    cabinetTemperatureLimitC = static_cast<float>(halfDegreeSteps) * 0.5F;

    if (confirmLimitPressed && !resetLimitPressed) {
      temperatureLimitConfigured = true;
      temperatureLimitAdjusting = false;
      if (haveTemperature) {
        updateOvertemperatureAlarm(latestTemperatureC);
      }
      Serial.print("Temperature limit set to ");
      Serial.print(cabinetTemperatureLimitC, 1);
      Serial.println(" C");
    }
  }

  if (iotEvery(TEMPERATURE_SAMPLE_INTERVAL_MS, lastSampleMs)) {
    // Read once so the value and timestamp always describe the same sample.
    TemperatureReading reading{};
    if (readTemperatureC(reading.temperatureC)) {
      reading.timestampMs = millis();
      latestTemperatureC = reading.temperatureC;
      haveTemperature = true;
      updateOvertemperatureAlarm(reading.temperatureC);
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

  if (oledReady && iotEvery(OLED_REFRESH_INTERVAL_MS, lastOledRefreshMs)) {
    // Refresh often enough to show potentiometer changes while configuring.
    const String temperatureLine = haveTemperature
        ? "Temperature: " + String(latestTemperatureC, 1) + " C"
        : "Temperature: Waiting";
    const String limitLine =
        "Limit: " + String(cabinetTemperatureLimitC, 1) + " C";
    iotDisplayLines(temperatureLine, limitLine,
                    temperatureLimitAdjusting
                        ? "Turn knob; Btn2 set"
                        : "Btn1 resets limit",
                    temperatureLimitAdjusting
                        ? "Press Btn2 to confirm"
                        : "Limit active");
  }

  static uint32_t lastHeartbeatMs = 0;
  if (isMqttConnected() && iotEvery(HEARTBEAT_INTERVAL_MS, lastHeartbeatMs)) {
    publishHeartbeat();
  }
}

void updateOvertemperatureAlarm(float temperatureC) {
  // Do not indicate a safe or unsafe temperature until the user confirms a limit.
  if (!temperatureLimitConfigured) {
    digitalWrite(IoTPins::LED_1, LOW);
    digitalWrite(IoTPins::LED_3, LOW);
    ledcWriteTone(BUZZER_LEDC_CHANNEL, 0);
    return;
  }

  const bool overTemperature = temperatureC > cabinetTemperatureLimitC;
  digitalWrite(IoTPins::LED_1, overTemperature ? HIGH : LOW);
  digitalWrite(IoTPins::LED_3, overTemperature ? LOW : HIGH);
  if (overTemperature) {
    ledcWriteTone(BUZZER_LEDC_CHANNEL, OVER_TEMPERATURE_BUZZER_FREQUENCY_HZ);
  } else {
    ledcWriteTone(BUZZER_LEDC_CHANNEL, 0);
  }
}

bool pollButtonPressed(ButtonState& button) {
  const bool reading = digitalRead(button.pin);
  const uint32_t now = millis();

  // Restart the debounce timer whenever the electrical reading changes.
  if (reading != button.lastReading) {
    button.lastReading = reading;
    button.lastChangeMs = now;
  }

  // Report only a debounced transition into the pressed (LOW) state.
  if (now - button.lastChangeMs >= BUTTON_DEBOUNCE_INTERVAL_MS &&
      reading != button.stableState) {
    button.stableState = reading;
    return button.stableState == LOW;
  }
  return false;
}
