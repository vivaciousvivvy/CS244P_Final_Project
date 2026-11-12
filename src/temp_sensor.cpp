
#include <Arduino.h>
#include "iot_common.h"
#include <Adafruit_BMP280.h>
#include <Preferences.h>
#include <temp_sensor.h>

Adafruit_BMP280 bmp;       // the sensor object we talk to
bool sensorReady = false;  // becomes true once the sensor is found
float temperatureOffsetC = 0.0F;

// The calibration offset lives in NVS flash so it survives reboots. It is only
// changed when someone explicitly calibrates against a reference thermometer;
// calibrating automatically at boot would bake whatever the cabinet happens to
// be at (e.g. 38 C after a watchdog reset) into a bogus offset.
static const char* CALIBRATION_NAMESPACE = "cabinetguard";
static const char* CALIBRATION_OFFSET_KEY = "tempOffsetC";
static constexpr float MAX_CALIBRATION_OFFSET_C = 10.0F;

static void loadCalibrationOffset() {
  Preferences prefs;
  prefs.begin(CALIBRATION_NAMESPACE, true);  // read-only
  temperatureOffsetC = prefs.getFloat(CALIBRATION_OFFSET_KEY, 0.0F);
  prefs.end();

  Serial.print("Loaded calibration offset: ");
  Serial.print(temperatureOffsetC);
  Serial.println(" C");
}

static bool saveCalibrationOffset(float offsetC) {
  Preferences prefs;
  prefs.begin(CALIBRATION_NAMESPACE, false);
  const bool ok = prefs.putFloat(CALIBRATION_OFFSET_KEY, offsetC) == sizeof(float);
  prefs.end();
  return ok;
}


bool initializeTemperatureSensor() {
  loadCalibrationOffset();

  iotInitI2C();   // start I2C on pins 21 (SDA) and 22 (SCL)
  iotI2CScan();   // print every device on the bus, useful for checking wiring

  sensorReady = bmp.begin(IoTPins::BMP280_ADDR);  // try address 0x76

  if (!sensorReady) {
    Serial.println("BMP280 not found. Check wiring and the scan above.");
    return false;
  }

  Serial.println("BMP280 ready");
  return true;
}


bool readTemperatureC(float& temperatureC) {
  if (!sensorReady) {
    return false;            // no sensor, so no reading
  }

  float value = bmp.readTemperature();

  if (isnan(value)) {        // "not a number" means the read failed
    return false;
  }

  temperatureC = value + temperatureOffsetC;      // hand the answer back
  return true;
}



bool calibrateTemperatureSensor(float referenceTemperatureC) {
  if (!sensorReady) {
    return false;
  }

  float raw = bmp.readTemperature();
  if (isnan(raw)) {
    return false;
  }

  const float offsetC = referenceTemperatureC - raw;
  if (fabsf(offsetC) > MAX_CALIBRATION_OFFSET_C) {
    // A BMP280 is not off by this much; the reference value is probably a typo.
    Serial.print("Calibration rejected: offset ");
    Serial.print(offsetC);
    Serial.println(" C is implausibly large");
    return false;
  }

  if (!saveCalibrationOffset(offsetC)) {
    Serial.println("Calibration failed: could not save offset to flash");
    return false;
  }
  temperatureOffsetC = offsetC;

  Serial.print("Calibration offset saved: ");
  Serial.print(temperatureOffsetC);
  Serial.println(" C");
  return true;
}

bool clearTemperatureCalibration() {
  if (!saveCalibrationOffset(0.0F)) {
    Serial.println("Could not clear calibration offset in flash");
    return false;
  }
  temperatureOffsetC = 0.0F;
  Serial.println("Calibration offset cleared");
  return true;
}