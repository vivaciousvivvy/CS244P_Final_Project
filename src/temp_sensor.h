#pragma once

// Public interface for temperature readings and sensor calibration.

bool initializeTemperatureSensor();
bool readTemperatureC(float& temperatureC);
// Sets the offset so the current reading matches referenceTemperatureC and
// saves it to flash. Only call this on demand (e.g. the "cal" serial command).
bool calibrateTemperatureSensor(float referenceTemperatureC);
bool clearTemperatureCalibration();
