#include "mqtt.h"
#include "log.h"
#include "config.h"
#include "ha.h"
#include <WiFiClient.h>

// Global variables
WiFiClient espClient;
PubSubClient mqttClient(espClient);
MQTTConfig mqttConfig;

// Reconnection parameters
const int MQTT_RECONNECT_DELAY = 5000;  // 5 seconds between reconnection attempts
const uint16_t MQTT_BUFFER_SIZE = 1536; // HA discovery payloads are ~700 bytes
unsigned long lastReconnectAttempt = 0;

// Callback for incoming messages
void mqttCallback(char* topic, byte* payload, unsigned int length) {
    // Convert payload to a null-terminated string
    char message[length + 1];
    memcpy(message, payload, length);
    message[length] = '\0';
    LOG_INFO_F("MQTT message on %s: %s", topic, message);

    if (!handleHAMessage(topic, message)) {
        LOG_DEBUG_F("Unhandled MQTT topic: %s", topic);
    }
}

String mqttTopic(const char* suffix) {
    return mqttConfig.topicPrefix + "/" + suffix;
}

bool subscribeTopic(const char* fullTopic) {
    bool ok = mqttClient.subscribe(fullTopic);
    LOG_INFO_F("Subscribe %s: %s", fullTopic, ok ? "ok" : "FAILED");
    return ok;
}

MQTTConfig getMQTTConfig() {
    return mqttConfig;
}

bool connectMQTT() {
    LOG_INFO_F("Connecting to MQTT server: %s:%d", mqttConfig.server.c_str(), mqttConfig.port);
    
    // Last will: HA marks every entity unavailable if the gateway drops off
    String willTopic = mqttTopic("status");
    const char* user = mqttConfig.username.length() > 0 ? mqttConfig.username.c_str() : nullptr;
    const char* pass = mqttConfig.username.length() > 0 ? mqttConfig.password.c_str() : nullptr;
    bool connected = mqttClient.connect(mqttConfig.clientId.c_str(), user, pass,
                                        willTopic.c_str(), 1, true, "offline");

    if (connected) {
        LOG_INFO("Connected to MQTT broker");

        mqttClient.publish(willTopic.c_str(), "online", true);
        subscribeHATopics();
        publishDiscovery();

        return true;
    } else {
        LOG_WARNING_F("Failed to connect to MQTT broker, rc=%d", mqttClient.state());
        return false;
    }
}

void disconnectMQTT() {
    if (mqttClient.connected()) {
        mqttClient.publish(mqttTopic("status").c_str(), "offline", true);
        mqttClient.disconnect();
        LOG_INFO("Disconnected from MQTT broker");
    }
}

bool publishRaw(const char* fullTopic, const char* payload, bool retain) {
    if (!mqttClient.connected()) {
        return false;
    }
    LOG_DEBUG_F("Publishing to %s: %s", fullTopic, payload);
    return mqttClient.publish(fullTopic, payload, retain);
}

bool publishMessage(const char* topic, const char* payload, bool retain) {
    if (!mqttClient.connected()) {
        LOG_WARNING("Cannot publish: Not connected to MQTT broker");
        return false;
    }
    return publishRaw(mqttTopic(topic).c_str(), payload, retain);
}

bool isConnected() {
    return mqttClient.connected();
}

void handleMQTTLoop() {
    if (!mqttConfig.enabled) {
        return;
    }
    
    // No point trying (each attempt blocks ~3 s) without a WiFi connection
    if (WiFi.status() != WL_CONNECTED) {
        return;
    }

    // Check if we need to reconnect
    if (!mqttClient.connected()) {
        unsigned long now = millis();
        if (now - lastReconnectAttempt > MQTT_RECONNECT_DELAY) {
            lastReconnectAttempt = now;
            LOG_INFO("Attempting MQTT reconnection...");
            
            if (connectMQTT()) {
                lastReconnectAttempt = 0; // Reset after successful connection
            }
        }
    } else {
        // Handle normal MQTT loop when connected
        mqttClient.loop();
    }
}

void initMQTT() {
    LOG_INFO("Initializing MQTT client...");
    
    // Set default values
    mqttConfig.enabled = false;
    mqttConfig.server = "";
    mqttConfig.port = 1883;
    mqttConfig.username = "";
    mqttConfig.password = "";
    
    // Create unique client ID using ESP chip ID
    char clientIdBuffer[32];
    sprintf(clientIdBuffer, "wirelessthermo-%x", (uint32_t)ESP.getEfuseMac());
    mqttConfig.clientId = String(clientIdBuffer);
    
    mqttConfig.topicPrefix = "wirelessthermo";
    
    // Try to load from config
    Config config = getCurrentConfig();
    if (config.mqttServer.length() > 0) {
        mqttConfig.enabled = config.mqttEnabled;
        mqttConfig.server = config.mqttServer;
        mqttConfig.port = config.mqttPort;
        mqttConfig.topicPrefix = config.mqttTopicPrefix;
        
        if (config.mqttUsername.length() > 0) {
            mqttConfig.username = config.mqttUsername;
            mqttConfig.password = config.mqttPassword;
        }
    }
    
    // Set up client
    mqttClient.setServer(mqttConfig.server.c_str(), mqttConfig.port);
    mqttClient.setCallback(mqttCallback);
    mqttClient.setBufferSize(MQTT_BUFFER_SIZE);
    
    // Try to connect if enabled and WiFi is connected
    if (mqttConfig.enabled && WiFi.status() == WL_CONNECTED) {
        connectMQTT();
    }
    
    LOG_INFO("MQTT client initialized");
}