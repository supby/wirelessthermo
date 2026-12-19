#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

#ifndef OT_IN_PIN_DEFAULT
#define OT_IN_PIN_DEFAULT 8
#endif
#ifndef OT_OUT_PIN_DEFAULT
#define OT_OUT_PIN_DEFAULT 10
#endif


// Default configuration
struct Config {
    String wifiSsid = "";
    String wifiPassword = "";
    String mqttServer = "";
    int mqttPort = 1883;
    String mqttUsername = "";
    String mqttPassword = "";
    String mqttTopicPrefix = "wirelessthermo";
    bool mqttEnabled = false;

    // OpenTherm adapter pins: per-board defaults from platformio.ini
    int otInPin = OT_IN_PIN_DEFAULT;    // adapter output -> ESP input (from boiler)
    int otOutPin = OT_OUT_PIN_DEFAULT;  // ESP output -> adapter input (to boiler)

    // Boiler control
    float chMaxSetpoint = 75.0;    // upper limit for the flow setpoint, °C
    int failsafeTimeoutMin = 15;   // minutes without HA command/heartbeat before fail-safe
    float failsafeSetpoint = 40.0; // fail-safe flow setpoint, °C (0 = CH off)

    // BLE link to the wireless thermostat controller. Off by default: when
    // off, the Bluetooth stack is never started and its memory is freed.
    bool bleEnabled = false;

    // Who controls central heating: "ha" (Home Assistant over MQTT) or
    // "ble" (the gateway heats from the wireless thermostat's room temperature).
    // "ble" needs bleEnabled.
    String controlSource = "ha";
    // Controller mode: flow = bleFlowMin + bleFlowGain x (target - room),
    // at most bleFlowMax (°C)
    float bleFlowMin = 35.0;
    float bleFlowMax = 60.0;
    float bleFlowGain = 10.0;

    // Home Assistant mode only: set the flow temperature from the outdoor
    // temperature (sent by HA to <prefix>/outdoor/set) instead of HA's flow
    // setpoint. flow = 20 + curveShift + curveSlope x (20 - outdoor).
    // Without a recent outdoor temperature, HA's flow setpoint is used.
    bool flowFromCurve = false;
    float curveSlope = 1.0;
    float curveShift = 0.0;

    // SHA-256 (hex) of the firmware-update password; empty = not set yet.
    // Never sent to the web UI.
    String updatePasswordHash = "";
};


// Settings are stored in NVS (survive firmware updates). Settings from
// older firmware (/config.json on SPIFFS) are imported on first boot.
bool saveConfiguration(const Config &config);
void initConfig();
Config getCurrentConfig();

// Firmware-update password
String hashPassword(const String& password);
bool hasUpdatePassword();
bool checkUpdatePassword(const String& password);

#endif
