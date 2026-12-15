#ifndef WIFI_H
#define WIFI_H

#include <Arduino.h>
#include <ArduinoJson.h>
#include <WiFi.h>

// mDNS / DHCP host name: the web UI is at http://wirelessthermo.local/
#ifndef GATEWAY_HOSTNAME
#define GATEWAY_HOSTNAME "wirelessthermo"
#endif

void initWiFi();

// Advertise GATEWAY_HOSTNAME.local and the web UI (_http._tcp) over mDNS.
// Call once the web server is up.
void initMDNS();

// Call from loop(): while in setup (AP) mode with a saved SSID, retries the
// saved network in the background and leaves AP mode once it connects
void handleWiFiLoop();

// true while the gateway runs its own "wirelessthermo" access point
bool isWiFiSetupMode();

#endif
