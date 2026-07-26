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
bool publishMessage(const char* topic, const char* payload);
bool isConnected();
void handleMQTTLoop();
MQTTConfig getMQTTConfig();