#ifndef BLE_H
#define BLE_H

#include <Arduino.h>

// BLE Service and Characteristic UUIDs (shared with controller)
#define BLE_SERVICE_UUID        "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define BLE_CHARACTERISTIC_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a8"

#define BLE_DEVICE_NAME "WirelessThermo_GW"

// Data structure received from the thermostat controller via BLE notifications
// Temperatures may carry decimals (e.g. 21.4); a value the controller
// leaves out is NAN (a BMP280 has no humidity, for example).
struct ThermostatData {
    float currentTemp;
    float currentHumidity;
    float targetTemp;
    int mode;          // 0=off, 1=heating, 2=cooling
    bool relayActive;
    bool valid;        // true if data has been received at least once
    unsigned long lastUpdateMs;  // millis() of the last notification
};

// Initialize BLE Client (Central) - starts scanning for the thermostat
void initBLE();

// true once initBLE() has run (BLE stays off in WiFi setup mode)
bool isBLEInitialized();

// Run BLE housekeeping (reconnection logic) - call from loop()
void handleBLELoop();

// Check if connected to the thermostat BLE server
bool isBLEConnected();

// Get the latest thermostat data received via BLE notification
ThermostatData getBLEData();

// Send a command to the thermostat (set target temperature)
bool sendBLETargetTemp(int targetTemp);

// Send a command to the thermostat (set mode: 0=off, 1=heating, 2=cooling)
bool sendBLEMode(int mode);

// Send a raw JSON command string to the thermostat
bool sendBLECommand(const char* json);

#endif
