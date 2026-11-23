#pragma once

// Wi-Fi connection management for CabinetGuard.

// Start connecting to Wi-Fi. Call once in setup().
bool initializeWifi();

// Check the connection and retry if it dropped. Call every loop().
void maintainWifiConnection();