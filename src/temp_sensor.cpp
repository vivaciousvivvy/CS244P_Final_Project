
#include <Arduino.h>
#include "iot_common.h"
#include <Adafruit_BMP280.h>
#include <temp_sensor.h>

Adafruit_BMP280 bmp;       // the sensor object we talk to
bool sensorReady = false;  // becomes true once the sensor is found
float temperatureOffsetC = 0.0F;


bool initializeTemperatureSensor() {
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

  temperatureOffsetC = referenceTemperatureC - raw;

  Serial.print("Calibration offset: ");
  Serial.print(temperatureOffsetC);
  Serial.println(" C");
  return true;
}