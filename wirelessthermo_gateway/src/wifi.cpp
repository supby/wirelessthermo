#include "wifi.h"
#include "log.h"
#include "config.h"
#include "display.h"
#include "boiler.h"
#include <esp_wifi.h>
#include <ESPmDNS.h>
#include "ha.h"

// Configuration constants
const char* AP_SSID = "wirelessthermo";       // Access point name when in AP mode
const char* AP_PASSWORD = "wirelessthermo";   // Access point password
const int CONNECTION_TIMEOUT = 10000;         // WiFi connection timeout in milliseconds
const unsigned long RETRY_INTERVAL = 60000;   // retry the saved network every 60 s in setup mode
const unsigned long RETRY_WINDOW = 15000;     // how long one background attempt may take

// The Lolin C3 Mini's antenna is marginal: keep TX power low. 8.5 dBm is
// the usual fix for this board, but with the OpenTherm hat stacked on top
// it could not join the home WiFi while 5 dBm could (at 15 dBm and above
// even the access point was invisible). Also, nothing may sit over the antenna end of the board - with
// the OpenTherm hat stacked on top the access point could not be seen at all.
// The driver resets the power when an interface starts, so it is applied on
// the START events and re-checked every 10 s.
#ifndef WIFI_TX_POWER
#define WIFI_TX_POWER WIFI_POWER_5dBm
#endif
static const wifi_power_t TX_POWER = WIFI_TX_POWER;  // per board, platformio.ini

static bool setupMode = false;
static bool retrying = false;
static unsigned long lastRetry = 0;

bool isWiFiSetupMode() {
    return setupMode;
}

static void applyTxPower() {
    int8_t current = 0;
    if (esp_wifi_get_max_tx_power(&current) == ESP_OK && current > (int8_t)TX_POWER) {
        WiFi.setTxPower(TX_POWER);
        LOG_INFO_F("WiFi tx power %.2f -> %.2f dBm", current / 4.0f, (int8_t)TX_POWER / 4.0f);
    }
}

static void onWiFiEvent(WiFiEvent_t event, WiFiEventInfo_t info) {
    switch (event) {
        case ARDUINO_EVENT_WIFI_AP_START:
        case ARDUINO_EVENT_WIFI_STA_START:
            WiFi.setTxPower(TX_POWER);
            break;
        case ARDUINO_EVENT_WIFI_AP_STACONNECTED:
            LOG_INFO_F("AP: client " MACSTR " connected", MAC2STR(info.wifi_ap_staconnected.mac));
            break;
        case ARDUINO_EVENT_WIFI_AP_STADISCONNECTED:
            LOG_INFO_F("AP: client " MACSTR " disconnected", MAC2STR(info.wifi_ap_stadisconnected.mac));
            break;
        case ARDUINO_EVENT_WIFI_AP_STAIPASSIGNED:
            LOG_INFO_F("AP: assigned " IPSTR " to a client", IP2STR(&info.wifi_ap_staipassigned.ip));
            break;
        case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
            if (!setupMode) LOG_WARNING("WiFi disconnected, reconnecting...");
            break;
        case ARDUINO_EVENT_WIFI_STA_GOT_IP:
            LOG_INFO_F("WiFi connected, IP %s", WiFi.localIP().toString().c_str());
            break;
        default:
            break;
    }
}

bool connectToWiFi() {
    Config config = getCurrentConfig();
    
    LOG_INFO_F("Connecting to WiFi: %s", config.wifiSsid.c_str());
    
    WiFi.mode(WIFI_STA);
    WiFi.setTxPower(TX_POWER);
    WiFi.setAutoReconnect(true);
    WiFi.begin(config.wifiSsid.c_str(), config.wifiPassword.c_str());
    
    // Try to connect with timeout
    unsigned long startTime = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startTime < CONNECTION_TIMEOUT) {
      // Keep OpenTherm traffic going while we wait
      unsigned long waitStart = millis();
      while (millis() - waitStart < 500) {
        handleBoilerLoop();
        delay(5);
      }
      LOG_PRINT(".");
    }
    
    if (WiFi.status() == WL_CONNECTED) {
      LOG_INFO_F("Connected! IP address: %s", WiFi.localIP().toString().c_str());
      return true;
    } else {
      LOG_WARNING("Connection failed");
      return false;
    }
}

void setupAccessPoint(bool keepStation) {

    // AP+STA lets us keep retrying the saved network in the background
    WiFi.mode(keepStation ? WIFI_AP_STA : WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASSWORD);
    applyTxPower();
    setupMode = true;
    lastRetry = millis();

    LOG_INFO_F("Setup mode: access point '%s' started, open http://%s/", AP_SSID,
               WiFi.softAPIP().toString().c_str());
    wifi_config_t apCfg;
    esp_wifi_get_config(WIFI_IF_AP, &apCfg);
    int8_t power = 0;
    esp_wifi_get_max_tx_power(&power);
    LOG_INFO_F("AP channel %d, auth %d, tx power %.2f dBm", apCfg.ap.channel, apCfg.ap.authmode, power / 4.0f);
}

void initWiFi() {
    WiFi.onEvent(onWiFiEvent);
    WiFi.setHostname(GATEWAY_HOSTNAME);  // DHCP name; must be set before the interface starts

    Config config = getCurrentConfig();
    bool haveSsid = config.wifiSsid.length() > 0 && config.wifiSsid != "null";

    if (haveSsid && connectToWiFi()) {
        setupMode = false;
        updateDisplayState(DisplayState{
            .wifiConnected = true,
            .apMode = false,
            .mqttConnected = false,
            .bleConnected = false,
            .ipAddress = WiFi.localIP().toString()
        });
        return;
    }

    if (!haveSsid) {
        LOG_WARNING("No WiFi configured");
    }
    setupAccessPoint(haveSsid);

    updateDisplayState(DisplayState{
        .wifiConnected = false,
        .apMode = true,
        .mqttConnected = false,
        .bleConnected = false,
        .ipAddress = WiFi.softAPIP().toString()
    });
}

void handleWiFiLoop() {
    static unsigned long lastPowerCheck = 0;
    if (millis() - lastPowerCheck > 10000) {
        lastPowerCheck = millis();
        applyTxPower();
    }

    if (!setupMode) return;

    Config config = getCurrentConfig();
    if (config.wifiSsid.length() == 0 || config.wifiSsid == "null") return;

    unsigned long now = millis();

    if (retrying) {
        if (WiFi.status() == WL_CONNECTED) {
            // Saved network is back (e.g. router finished booting after a power cut)
            retrying = false;
            setupMode = false;
            WiFi.softAPdisconnect(true);
            WiFi.mode(WIFI_STA);
            LOG_INFO_F("Saved WiFi '%s' is reachable again, leaving setup mode (IP %s)",
                       config.wifiSsid.c_str(), WiFi.localIP().toString().c_str());
        } else if (now - lastRetry > RETRY_WINDOW) {
            retrying = false;
            WiFi.disconnect(false, false);
        }
        return;
    }

    // Don't hop channels while someone is using the setup page
    if (now - lastRetry >= RETRY_INTERVAL && WiFi.softAPgetStationNum() == 0) {
        lastRetry = now;
        retrying = true;
        LOG_INFO_F("Setup mode: retrying saved WiFi '%s'", config.wifiSsid.c_str());
        WiFi.begin(config.wifiSsid.c_str(), config.wifiPassword.c_str());
    }
}

void initMDNS() {
    // The mDNS responder follows the interfaces by itself: it answers on
    // the home network and, in setup mode, on the access point too
    if (!MDNS.begin(GATEWAY_HOSTNAME)) {
        LOG_ERROR("mDNS responder failed to start");
        return;
    }
    MDNS.setInstanceName("WirelessThermo Gateway");
    MDNS.addService("http", "tcp", 80);
    MDNS.addServiceTxt("http", "tcp", "path", "/");
    MDNS.addServiceTxt("http", "tcp", "model", GATEWAY_MODEL);
    MDNS.addServiceTxt("http", "tcp", "version", FIRMWARE_VERSION);
    LOG_INFO("mDNS: http://" GATEWAY_HOSTNAME ".local/");
}
