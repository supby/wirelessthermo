#include <Arduino.h>

// ESP32 BLE Server (Peripheral) Code
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

// Define UUIDs for our service and characteristic
#define SERVICE_UUID        "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHARACTERISTIC_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a8"

BLEServer* pServer = NULL;
BLECharacteristic* pCharacteristic = NULL;
bool deviceConnected = false;
int sensorValue = 0;

// Callback class for handling server connection events
class MyServerCallbacks: public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) {
      deviceConnected = true;
      Serial.println("Device connected");
    };

    void onDisconnect(BLEServer* pServer) {
      deviceConnected = false;
      Serial.println("Device disconnected");
      // Restart advertising when disconnected
      pServer->startAdvertising();
    }
};

void setup() {
  Serial.begin(115200);
  Serial.println("Starting BLE Gateway!");

  // Initialize the BLE device
  BLEDevice::init("ESP32_BLE_Gateway");
  
  // Create the BLE Server
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  // Create the BLE Service
  BLEService *pService = pServer->createService(SERVICE_UUID);

  // Create a BLE Characteristic
  pCharacteristic = pService->createCharacteristic(
                      CHARACTERISTIC_UUID,
                      BLECharacteristic::PROPERTY_READ   |
                      BLECharacteristic::PROPERTY_WRITE  |
                      BLECharacteristic::PROPERTY_NOTIFY
                    );

  // Add a descriptor to the characteristic
  pCharacteristic->addDescriptor(new BLE2902());

  // Start the service
  pService->start();

  // Start advertising
  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  pAdvertising->setMinPreferred(0x06);  
  pAdvertising->setMinPreferred(0x12);
  BLEDevice::startAdvertising();
  Serial.println("Characteristic defined! Now you can read it in your phone!");
}

void loop() {
  // Only send notifications if connected
  if (deviceConnected) {
    // Read sensor value or any data you want to send
    sensorValue = random(0, 100); // Example: random number
    
    // Convert value to string
    char txString[8];
    sprintf(txString, "%d", sensorValue);
    
    // Set the value and notify connected clients
    pCharacteristic->setValue(txString);
    pCharacteristic->notify();
    Serial.print("Sent value: ");
    Serial.println(sensorValue);
    
    delay(2000); // Wait 2 seconds between notifications
  }
}