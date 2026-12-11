#include "ble.h"
#include "log.h"
#include <NimBLEDevice.h>
#include <ArduinoJson.h>

// BLE central (client) for the wireless thermostat controller, using the
// NimBLE stack: much smaller in flash and RAM than the Arduino core's
// Bluedroid-based BLE library, which also leaked ~4 kB/h while scanning.

// BLE state
static NimBLEAddress serverAddress;
static bool haveServerAddress = false;
static NimBLEClient* pClient = nullptr;
static NimBLERemoteCharacteristic* pRemoteCharacteristic = nullptr;

static volatile bool doConnect = false;
static volatile bool connected = false;
static volatile bool scanning = false;
static bool initialized = false;

// Latest received thermostat data
static ThermostatData latestData = {NAN, NAN, NAN, 0, false, false, 0};

// Reconnection timing
static unsigned long lastScanAttempt = 0;
const unsigned long SCAN_INTERVAL = 10000;     // 10 s between scans
const uint32_t SCAN_DURATION_S = 5;            // each scan runs 5 s

// Notification callback - receives thermostat data from the controller
static void notifyCallback(
    NimBLERemoteCharacteristic* pBLERemoteCharacteristic,
    uint8_t* pData,
    size_t length,
    bool isNotify) {

    // Null-terminate the received data
    char buffer[256];
    size_t copyLen = (length < sizeof(buffer) - 1) ? length : sizeof(buffer) - 1;
    memcpy(buffer, pData, copyLen);
    buffer[copyLen] = '\0';

    LOG_DEBUG_F("BLE notification: %s", buffer);

    // Parse JSON data from thermostat
    StaticJsonDocument<128> doc;
    DeserializationError error = deserializeJson(doc, buffer);

    if (error) {
        LOG_WARNING_F("BLE JSON parse error: %s", error.c_str());
        return;
    }

    // Whole degrees or tenths; a missing (or null) value stays unknown
    latestData.currentTemp = doc["temp"] | NAN;
    latestData.currentHumidity = doc["hum"] | NAN;
    latestData.targetTemp = doc["target"] | NAN;
    latestData.mode = doc["mode"] | 0;
    latestData.relayActive = (doc["relay"] | 0) == 1;
    latestData.lastUpdateMs = millis();
    latestData.valid = true;
}

// Scan callback - finds the thermostat BLE server
class AdvertisedDeviceCallbacks : public NimBLEAdvertisedDeviceCallbacks {
    void onResult(NimBLEAdvertisedDevice* advertisedDevice) override {
        // Check if the device advertises our thermostat service
        if (advertisedDevice->isAdvertisingService(NimBLEUUID(BLE_SERVICE_UUID))) {
            NimBLEDevice::getScan()->stop();
            scanning = false;

            serverAddress = advertisedDevice->getAddress();  // includes the address type
            haveServerAddress = true;
            doConnect = true;

            LOG_INFO_F("Found thermostat: %s", serverAddress.toString().c_str());
        }
    }
};

// Client connect/disconnect callbacks
class ClientCallbacks : public NimBLEClientCallbacks {
    void onConnect(NimBLEClient* client) override {
        LOG_INFO("BLE connected to thermostat");
    }

    void onDisconnect(NimBLEClient* client) override {
        connected = false;
        pRemoteCharacteristic = nullptr;
        LOG_WARNING("BLE disconnected from thermostat");
    }
};

// One instance each, reused for every scan/connection
static AdvertisedDeviceCallbacks advertisedDeviceCallbacks;
static ClientCallbacks clientCallbacks;

// Connect to the thermostat BLE server
static bool connectToServer() {
    if (!haveServerAddress) return false;
    LOG_INFO_F("Connecting to thermostat at %s", serverAddress.toString().c_str());

    // Create the client once and reuse it
    if (pClient == nullptr) {
        pClient = NimBLEDevice::createClient();
        pClient->setClientCallbacks(&clientCallbacks, false);
        pClient->setConnectTimeout(5);  // seconds
    }

    if (!pClient->connect(serverAddress)) {
        LOG_ERROR("Failed to connect to thermostat");
        return false;
    }
    LOG_INFO("Connected to thermostat BLE server");

    // Obtain a reference to the service
    NimBLERemoteService* pRemoteService = pClient->getService(NimBLEUUID(BLE_SERVICE_UUID));
    if (pRemoteService == nullptr) {
        LOG_ERROR("Failed to find thermostat service");
        pClient->disconnect();
        return false;
    }
    LOG_INFO("Found thermostat service");

    // Obtain a reference to the characteristic
    pRemoteCharacteristic = pRemoteService->getCharacteristic(NimBLEUUID(BLE_CHARACTERISTIC_UUID));
    if (pRemoteCharacteristic == nullptr) {
        LOG_ERROR("Failed to find thermostat characteristic");
        pClient->disconnect();
        return false;
    }
    LOG_INFO("Found thermostat characteristic");

    // Read current value
    if (pRemoteCharacteristic->canRead()) {
        std::string value = pRemoteCharacteristic->readValue();
        if (value.length() > 0) {
            LOG_INFO_F("Current characteristic value: %s", value.c_str());
        }
    }

    // Register for notifications
    if (pRemoteCharacteristic->canNotify()) {
        if (pRemoteCharacteristic->subscribe(true, notifyCallback)) {
            LOG_INFO("Registered for BLE notifications");
        } else {
            LOG_WARNING("Failed to subscribe to BLE notifications");
        }
    }

    connected = true;
    return true;
}

static void scanComplete(NimBLEScanResults results) {
    scanning = false;
    NimBLEDevice::getScan()->clearResults();  // free memory
}

// Start a background BLE scan (returns immediately)
static void startScan() {
    if (scanning) return;

    LOG_DEBUG("Starting BLE scan for thermostat...");
    scanning = true;
    if (!NimBLEDevice::getScan()->start(SCAN_DURATION_S, scanComplete, false)) {
        scanning = false;
        LOG_WARNING("BLE scan failed to start");
    }
}

void initBLE() {
    LOG_INFO("Initializing BLE Client (NimBLE)...");

    NimBLEDevice::init(BLE_DEVICE_NAME);

    // Configure the scan once
    NimBLEScan* pBLEScan = NimBLEDevice::getScan();
    pBLEScan->setAdvertisedDeviceCallbacks(&advertisedDeviceCallbacks, false);
    pBLEScan->setInterval(1349);
    pBLEScan->setWindow(449);
    pBLEScan->setActiveScan(true);
    pBLEScan->setMaxResults(0);  // don't store results: the callback handles each device

    initialized = true;

    // Start initial scan
    startScan();

    LOG_INFO("BLE Client initialized");
}

bool isBLEInitialized() {
    return initialized;
}

void handleBLELoop() {
    if (!initialized) return;

    // If we found the server, try to connect
    if (doConnect) {
        doConnect = false;
        if (connectToServer()) {
            LOG_INFO("Successfully connected to thermostat via BLE");
        } else {
            LOG_WARNING("Failed to connect to thermostat, will retry...");
        }
    }

    // If disconnected, periodically scan for the thermostat
    if (!connected && !doConnect && !scanning) {
        unsigned long now = millis();
        if (now - lastScanAttempt >= SCAN_INTERVAL) {
            lastScanAttempt = now;
            startScan();
        }
    }
}

bool isBLEConnected() {
    return connected;
}

ThermostatData getBLEData() {
    return latestData;
}

bool sendBLETargetTemp(int targetTemp) {
    StaticJsonDocument<64> doc;
    doc["target"] = targetTemp;

    char buffer[64];
    serializeJson(doc, buffer, sizeof(buffer));

    return sendBLECommand(buffer);
}

bool sendBLEMode(int mode) {
    StaticJsonDocument<64> doc;
    doc["mode"] = mode;

    char buffer[64];
    serializeJson(doc, buffer, sizeof(buffer));

    return sendBLECommand(buffer);
}

bool sendBLECommand(const char* json) {
    if (!connected || pRemoteCharacteristic == nullptr) {
        LOG_WARNING("Cannot send BLE command: not connected");
        return false;
    }

    LOG_INFO_F("Sending BLE command: %s", json);
    return pRemoteCharacteristic->writeValue((uint8_t*)json, strlen(json));
}
