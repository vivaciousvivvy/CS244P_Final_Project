#pragma once
#include "cabinet_types.h"

// MQTT connection to EMQX Cloud for CabinetGuard.

// Build topic names and set up the secure connection. Call once in setup().
bool initializeMqtt();

// Connect, reconnect, and keep the connection alive. Call every loop().
void maintainMqttConnection();

// True while connected to the broker.
bool isMqttConnected();

// Send one temperature reading. Returns true if the broker accepted it.
bool publishReading(const TemperatureReading& reading);

// Send an "I'm alive" message with uptime and Wi-Fi signal.
bool publishHeartbeat();