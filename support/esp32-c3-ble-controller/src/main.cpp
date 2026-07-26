#include <Arduino.h>

// ESP32 BLE Client (Central) Code
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>
#include <BLEClient.h>

// The service UUID we are looking for
#define SERVICE_UUID        "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHARACTERISTIC_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a8"

static BLEAddress *serverAddress;
static boolean doConnect = false;
static boolean connected = false;
static BLERemoteCharacteristic* pRemoteCharacteristic;
static BLEClient* pClient;

// Callback function for when data is received
static void notifyCallback(
  BLERemoteCharacteristic* pBLERemoteCharacteristic,
  uint8_t* pData,
  size_t length,
  bool isNotify) {
    Serial0.print("Received notification: ");
    Serial0.write(pData, length);
    Serial0.println();
}

// Scan for BLE servers and find the first one that advertises the service we are looking for
class MyAdvertisedDeviceCallbacks: public BLEAdvertisedDeviceCallbacks {
  void onResult(BLEAdvertisedDevice advertisedDevice) {
    Serial0.print("BLE Device found: ");
    Serial0.println(advertisedDevice.toString().c_str());

    // Check if the device advertises our service
    if (advertisedDevice.haveServiceUUID() && advertisedDevice.isAdvertisingService(BLEUUID(SERVICE_UUID))) {
      BLEDevice::getScan()->stop();
      serverAddress = new BLEAddress(advertisedDevice.getAddress());
      doConnect = true;
      Serial0.println("Found our server!");
    }
  }
};

// Connect to the BLE Server with specific service and characteristic
bool connectToServer() {
  Serial0.print("Forming a connection to ");
  Serial0.println(serverAddress->toString().c_str());
  
  pClient = BLEDevice::createClient();
  Serial0.println(" - Created client");

  // Connect to the server
  pClient->connect(*serverAddress);
  Serial0.println(" - Connected to server");

  // Obtain a reference to the service in the server
  BLERemoteService* pRemoteService = pClient->getService(BLEUUID(SERVICE_UUID));
  if (pRemoteService == nullptr) {
    Serial0.print("Failed to find our service UUID: ");
    Serial0.println(SERVICE_UUID);
    pClient->disconnect();
    return false;
  }
  Serial0.println(" - Found our service");

  // Obtain a reference to the characteristic in the service
  pRemoteCharacteristic = pRemoteService->getCharacteristic(BLEUUID(CHARACTERISTIC_UUID));
  if (pRemoteCharacteristic == nullptr) {
    Serial0.print("Failed to find our characteristic UUID: ");
    Serial0.println(CHARACTERISTIC_UUID);
    pClient->disconnect();
    return false;
  }
  Serial0.println(" - Found our characteristic");

  // Read the value of the characteristic
  if(pRemoteCharacteristic->canRead()) {
    std::string value = pRemoteCharacteristic->readValue();
    Serial0.print("The characteristic value was: ");
    Serial0.println(value.c_str());
  }

  // Register for notifications if available
  if(pRemoteCharacteristic->canNotify()) {
    pRemoteCharacteristic->registerForNotify(notifyCallback);
  }

  connected = true;
  return true;
}

void setup() {
  Serial0.begin(115200);
  Serial0.println("Starting BLE Controller application...");
  
  BLEDevice::init("ESP32_BLE_Controller");

  // Scan for servers
  BLEScan* pBLEScan = BLEDevice::getScan();
  pBLEScan->setAdvertisedDeviceCallbacks(new MyAdvertisedDeviceCallbacks());
  pBLEScan->setInterval(1349);
  pBLEScan->setWindow(449);
  pBLEScan->setActiveScan(true);
  pBLEScan->start(5, false); // Scan for 5 seconds
}

void loop() {
  // If we found a server, try to connect to it
  if (doConnect) {
    if (connectToServer()) {
      Serial0.println("Connected to the BLE Server.");
    } else {
      Serial0.println("Failed to connect to the server.");
    }
    doConnect = false;
  }

  // Send data to server if we're connected
  if (connected) {
    // Example of writing a value to the characteristic
    String newValue = "Time since boot: " + String(millis()/1000);
    Serial0.println("Setting new characteristic value to: " + newValue);
    
    // Write the value
    pRemoteCharacteristic->writeValue(newValue.c_str(), newValue.length());
    
    delay(1000); // Wait for 1 second
  } else if(!doConnect) {
    // Reconnect if disconnected
    BLEDevice::getScan()->start(0);  // Scan forever
  }
  
  delay(1000);
}