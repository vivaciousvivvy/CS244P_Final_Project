#pragma once

// Shared data structures for temperature readings and connectivity gaps.

#include <Arduino.h>

struct TemperatureReading {
  float temperatureC;
  uint32_t timestampMs;   // millis() when the reading was taken
};

struct ConnectivityGap {
  uint64_t startedAtEpochSeconds;
  uint64_t endedAtEpochSeconds;
};