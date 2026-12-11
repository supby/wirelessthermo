#include "ble.h"
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include <ArduinoJson.h>
#include "ui_adapter.h"

// BLE objects
static BLEServer* pServer = NULL;
static BLECharacteristic* pCharacteristic = NULL;
static bool deviceConnected = false;
static bool oldDeviceConnected = false;

// Command handling
static volatile bool commandPending = false;
static ThermostatCommand pendingCommand = {false, 0, false, 0};

// Callback class for handling server connection events
class ServerCallbacks : public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) {
        deviceConnected = true;
        Serial.println("[BLE] Client connected");
    }

    void onDisconnect(BLEServer* pServer) {
        deviceConnected = false;
        Serial.println("[BLE] Client disconnected");
    }
};

// Callback class for handling characteristic write events (commands from gateway)
class CharacteristicCallbacks : public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic* pCharacteristic) {
        std::string value = pCharacteristic->getValue();
        if (value.length() > 0) {
            Serial.print("[BLE] Received command: ");
            Serial.println(value.c_str());

            // Parse JSON command
            StaticJsonDocument<128> doc;
            DeserializationError error = deserializeJson(doc, value.c_str());

            if (error) {
                Serial.print("[BLE] JSON parse error: ");
                Serial.println(error.c_str());
                return;
            }

            // Extract command fields
            if (doc.containsKey("target")) {
                pendingCommand.hasNewTarget = true;
                pendingCommand.newTargetTemp = doc["target"].as<int>();
            }
            if (doc.containsKey("mode")) {
                pendingCommand.hasNewMode = true;
                pendingCommand.newMode = doc["mode"].as<int>();
            }

            commandPending = true;
        }
    }
};

void initBLE() {
    Serial.println("[BLE] Initializing BLE Server...");

    // Initialize the BLE device
    BLEDevice::init(BLE_DEVICE_NAME);

    // Create the BLE Server
    pServer = BLEDevice::createServer();
    pServer->setCallbacks(new ServerCallbacks());

    // Create the BLE Service
    BLEService* pService = pServer->createService(BLE_SERVICE_UUID);

    // Create a BLE Characteristic with read, write, and notify properties
    pCharacteristic = pService->createCharacteristic(
        BLE_CHARACTERISTIC_UUID,
        BLECharacteristic::PROPERTY_READ |
        BLECharacteristic::PROPERTY_WRITE |
        BLECharacteristic::PROPERTY_NOTIFY
    );

    // Add notification descriptor
    pCharacteristic->addDescriptor(new BLE2902());

    // Set write callback for receiving commands
    pCharacteristic->setCallbacks(new CharacteristicCallbacks());

    // Start the service
    pService->start();

    // Start advertising
    BLEAdvertising* pAdvertising = BLEDevice::getAdvertising();
    pAdvertising->addServiceUUID(BLE_SERVICE_UUID);
    pAdvertising->setScanResponse(true);
    pAdvertising->setMinPreferred(0x06);
    pAdvertising->setMinPreferred(0x12);
    BLEDevice::startAdvertising();

    Serial.println("[BLE] Server started, advertising...");
}

void updateBLEData(const ThermostatData &data) {
    if (!deviceConnected) {
        // Handle advertising restart after disconnect
        if (oldDeviceConnected) {
            delay(500);  // Give the BLE stack time to get ready
            pServer->startAdvertising();
            Serial.println("[BLE] Restarting advertising");
            oldDeviceConnected = false;
        }
        return;
    }

    // Track connection state change
    if (!oldDeviceConnected) {
        oldDeviceConnected = true;
    }

    // Build JSON payload with thermostat data
    StaticJsonDocument<128> doc;
    // One decimal, e.g. "temp":21.4. Dividing a whole number of tenths by
    // 10.0 (a double) serialises cleanly; a float 21.4f would print as
    // 21.39999962.
    doc["temp"] = data.currentTempTenths / 10.0;
    // No humidity (BMP280 or sensor failure): leave the key out rather
    // than send a bogus value the gateway would forward to Home Assistant
    if (data.currentHumidity != UI_VALUE_NONE) {
        doc["hum"] = data.currentHumidity;
    }
    doc["target"] = data.targetTemp;
    doc["mode"] = data.mode;
    doc["relay"] = data.relayActive ? 1 : 0;

    char buffer[128];
    serializeJson(doc, buffer, sizeof(buffer));

    // Set the characteristic value and notify
    pCharacteristic->setValue(buffer);
    pCharacteristic->notify();
}

bool isBLEConnected() {
    return deviceConnected;
}

bool hasBLECommand() {
    return commandPending;
}

ThermostatCommand getBLECommand() {
    ThermostatCommand cmd = pendingCommand;
    // Reset pending state
    commandPending = false;
    pendingCommand = {false, 0, false, 0};
    return cmd;
}
