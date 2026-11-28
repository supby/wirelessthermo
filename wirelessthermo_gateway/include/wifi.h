#ifndef WIFI_H
#define WIFI_H

#include <Arduino.h>
#include <ArduinoJson.h>
#include <WiFi.h>

void initWiFi();

// Call from loop(): while in setup (AP) mode with a saved SSID, retries the
// saved network in the background and leaves AP mode once it connects
void handleWiFiLoop();

// true while the gateway runs its own "wirelessthermo" access point
bool isWiFiSetupMode();

#endif
