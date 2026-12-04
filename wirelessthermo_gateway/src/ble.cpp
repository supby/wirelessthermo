#include "ble.h"
#include "log.h"
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>
#include <BLEClient.h>
#include <ArduinoJson.h>

// BLE state
static BLEAddress* pServerAddress = NULL;
static BLEClient* pClient = NULL;
static BLERemoteCharacteristic* pRemoteCharacteristic = NULL;

static bool doConnect = false;
static bool connected = false;
static bool scanning = false;
static bool initialized = false;

// Latest received thermostat data
static ThermostatData latestData = {0, 0, 0, 0, false, false};

// Reconnection timing
static unsigned long lastScanAttempt = 0;
const unsigned long SCAN_INTERVAL = 10000;  // 10 seconds between scan attempts

// Notification callback - receives thermostat data from the controller
static void notifyCallback(
    BLERemoteCharacteristic* pBLERemoteCharacteristic,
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

    latestData.currentTemp = doc["temp"] | 0;
    latestData.currentHumidity = doc["hum"] | 0;
    latestData.targetTemp = doc["target"] | 0;
    latestData.mode = doc["mode"] | 0;
    latestData.relayActive = (doc["relay"] | 0) == 1;
    latestData.valid = true;
}

// Scan callback - finds the thermostat BLE server
class AdvertisedDeviceCallbacks : public BLEAdvertisedDeviceCallbacks {
    void onResult(BLEAdvertisedDevice advertisedDevice) {
        // Check if the device advertises our thermostat service
        if (advertisedDevice.haveServiceUUID() &&
            advertisedDevice.isAdvertisingService(BLEUUID(BLE_SERVICE_UUID))) {

            BLEDevice::getScan()->stop();
            scanning = false;

            if (pServerAddress != NULL) {
                delete pServerAddress;
            }
            pServerAddress = new BLEAddress(advertisedDevice.getAddress());
            doConnect = true;

            LOG_INFO_F("Found thermostat: %s", pServerAddress->toString().c_str());
        }
    }
};

// One instance for all scans: creating a new one per scan (every ~15 s)
// leaked memory until the gateway ran out of heap and crashed
static AdvertisedDeviceCallbacks advertisedDeviceCallbacks;
static bool scanConfigured = false;

// Client disconnect callback
class ClientCallbacks : public BLEClientCallbacks {
    void onConnect(BLEClient* pClient) {
        LOG_INFO("BLE connected to thermostat");
    }

    void onDisconnect(BLEClient* pClient) {
        connected = false;
        LOG_WARNING("BLE disconnected from thermostat");
    }
};

// Connect to the thermostat BLE server
static bool connectToServer() {
    LOG_INFO_F("Connecting to thermostat at %s", pServerAddress->toString().c_str());

    // Create client if needed
    if (pClient == NULL) {
        pClient = BLEDevice::createClient();
        pClient->setClientCallbacks(new ClientCallbacks());
    }

    // Connect to the server
    if (!pClient->connect(*pServerAddress)) {
        LOG_ERROR("Failed to connect to thermostat");
        return false;
    }
    LOG_INFO("Connected to thermostat BLE server");

    // Obtain a reference to the service
    BLERemoteService* pRemoteService = pClient->getService(BLEUUID(BLE_SERVICE_UUID));
    if (pRemoteService == nullptr) {
        LOG_ERROR("Failed to find thermostat service");
        pClient->disconnect();
        return false;
    }
    LOG_INFO("Found thermostat service");

    // Obtain a reference to the characteristic
    pRemoteCharacteristic = pRemoteService->getCharacteristic(BLEUUID(BLE_CHARACTERISTIC_UUID));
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
        pRemoteCharacteristic->registerForNotify(notifyCallback);
        LOG_INFO("Registered for BLE notifications");
    }

    connected = true;
    return true;
}

static void scanComplete(BLEScanResults results) {
    scanning = false;
    BLEDevice::getScan()->clearResults();  // free memory
}

// Start a BLE scan
static void startScan() {
    if (scanning) return;

    LOG_INFO("Starting BLE scan for thermostat...");
    BLEScan* pBLEScan = BLEDevice::getScan();
    if (!scanConfigured) {
        pBLEScan->setAdvertisedDeviceCallbacks(&advertisedDeviceCallbacks, true);
        pBLEScan->setInterval(1349);
        pBLEScan->setWindow(449);
        pBLEScan->setActiveScan(true);
        scanConfigured = true;
    }
    scanning = true;
    // Background scan: the callback form returns immediately (the plain
    // start(5) blocks the main loop - web server, OpenTherm - for 5 s)
    pBLEScan->start(5, scanComplete, false);
}

void initBLE() {
    LOG_INFO("Initializing BLE Client...");

    BLEDevice::init(BLE_DEVICE_NAME);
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
        if (connectToServer()) {
            LOG_INFO("Successfully connected to thermostat via BLE");
        } else {
            LOG_WARNING("Failed to connect to thermostat, will retry...");
        }
        doConnect = false;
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
    pRemoteCharacteristic->writeValue((uint8_t*)json, strlen(json));
    return true;
}
