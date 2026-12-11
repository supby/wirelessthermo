#ifndef HA_H
#define HA_H

#include <Arduino.h>

// Home Assistant MQTT integration for the boiler
//
// Topics (prefix = config.mqttTopicPrefix, default "wirelessthermo"):
//   <prefix>/status               online/offline (retained, LWT)
//   <prefix>/boiler/ot            online/offline (retained) - OpenTherm link
//   <prefix>/boiler/state         JSON boiler state (every 10 s and on change)
//   <prefix>/boiler/ch/set        ON/OFF          (command)
//   <prefix>/boiler/dhw/set       ON/OFF          (command)
//   <prefix>/boiler/setpoint/set  float, °C       (command)
//   <prefix>/boiler/heartbeat     anything        (command, keeps fail-safe away)
//   <prefix>/command              JSON {"ch":true,"dhw":true,"setpoint":55,"heartbeat":1}

#define HA_DISCOVERY_PREFIX "homeassistant"
#ifndef FIRMWARE_VERSION
#define FIRMWARE_VERSION "1.5.0"
#endif

// Device model shown in Home Assistant and on the status page.
// Set per board in platformio.ini (build_flags: -D GATEWAY_MODEL=...)
#ifndef GATEWAY_MODEL
#define GATEWAY_MODEL "ESP32 OpenTherm gateway"
#endif

// Publish retained discovery configs for all boiler entities
void publishDiscovery();

// Publish the boiler JSON state (and OT link availability)
void publishBoilerState();

// Request an immediate state publish from the next loop
void requestBoilerStatePublish();

// Periodic publishing - call from loop()
void handleHALoop();

// Handle an incoming MQTT message. Returns true if it was a boiler/HA topic.
bool handleHAMessage(const char* topic, const char* payload);

// Topics the gateway subscribes to (called after (re)connect)
void subscribeHATopics();

#endif
