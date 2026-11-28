#ifndef MQTT_H
#define MQTT_H

#include <Arduino.h>
#include <ArduinoJson.h>
#include <PubSubClient.h>
#include <WiFi.h>

// MQTT Connection parameters
struct MQTTConfig {
    bool enabled;
    String server;
    int port;
    String username;
    String password;
    String clientId;
    String topicPrefix;
};

// Function declarations
void initMQTT();
bool connectMQTT();
void disconnectMQTT();

// Publish to "<prefix>/<topic>"
bool publishMessage(const char* topic, const char* payload, bool retain = false);
// Publish to an absolute topic (e.g. "homeassistant/...")
bool publishRaw(const char* fullTopic, const char* payload, bool retain = false);
// Subscribe to an absolute topic
bool subscribeTopic(const char* fullTopic);
// Build "<prefix>/<suffix>"
String mqttTopic(const char* suffix);

bool isConnected();
void handleMQTTLoop();
MQTTConfig getMQTTConfig();

#endif
