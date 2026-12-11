#ifndef BLE_H
#define BLE_H

#include <Arduino.h>

// BLE Service and Characteristic UUIDs (shared with gateway)
#define BLE_SERVICE_UUID        "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define BLE_CHARACTERISTIC_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a8"

#define BLE_DEVICE_NAME "WirelessThermo"

// Data structure sent over BLE (as JSON in the characteristic)
struct ThermostatData {
    int currentTempTenths;  // tenths of °C (214 = 21.4); sent as "temp":21.4
    int currentHumidity;    // %RH, or UI_VALUE_NONE (then "hum" is left out)
    int targetTemp;
    int mode;          // 0=off, 1=heating, 2=cooling
    bool relayActive;
};

// Command structure received from gateway via BLE write
struct ThermostatCommand {
    bool hasNewTarget;
    int newTargetTemp;
    bool hasNewMode;
    int newMode;
};

// Initialize BLE Server
void initBLE();

// Update the BLE characteristic with current thermostat data
void updateBLEData(const ThermostatData &data);

// Check if a BLE client is connected
bool isBLEConnected();

// Check if a command was received from the gateway
bool hasBLECommand();

// Get the last received command (clears the pending flag)
ThermostatCommand getBLECommand();

#endif
