#include "mqtt.h"
#include "log.h"
#include "config.h"
#include "display.h"
#include <WiFiClient.h>

// Global variables
WiFiClient espClient;
PubSubClient mqttClient(espClient);
MQTTConfig mqttConfig;

// Reconnection parameters
const int MQTT_RECONNECT_DELAY = 5000;  // 5 seconds between reconnection attempts
unsigned long lastReconnectAttempt = 0;

// Callback for incoming messages
void mqttCallback(char* topic, byte* payload, unsigned int length) {
    LOG_INFO_F("Message arrived on topic: %s", topic);
    
    // Convert payload to string for logging
    char message[length + 1];
    memcpy(message, payload, length);
    message[length] = '\0';
    LOG_INFO_F("Payload: %s", message);
    
    // Here you would add specific handling for different topics
    // For example:
    // if (strcmp(topic, "wirelessthermo/command") == 0) {
    //     // Handle command
    // }
}

MQTTConfig getMQTTConfig() {
    return mqttConfig;
}

bool connectMQTT() {
    LOG_INFO_F("Connecting to MQTT server: %s:%d", mqttConfig.server.c_str(), mqttConfig.port);
    
    // Connect with credentials if provided
    bool connected = false;
    if (mqttConfig.username.length() > 0) {
        connected = mqttClient.connect(
            mqttConfig.clientId.c_str(), 
            mqttConfig.username.c_str(), 
            mqttConfig.password.c_str()
        );
    } else {
        connected = mqttClient.connect(mqttConfig.clientId.c_str());
    }
    
    if (connected) {
        LOG_INFO("Connected to MQTT broker");
        
        // Subscribe to topics
        String commandTopic = mqttConfig.topicPrefix + "/command";
        mqttClient.subscribe(commandTopic.c_str());
        LOG_INFO_F("Subscribed to: %s", commandTopic.c_str());
        
        // Update display state
        DisplayState displayState = {
            .wifiConnected = true,
            .apMode = false,
            .mqttConnected = true,
            .bleConnected = false,
            .ipAddress = WiFi.localIP().toString()
        };
        updateDisplayState(displayState);
        
        return true;
    } else {
        LOG_WARNING_F("Failed to connect to MQTT broker, rc=%d", mqttClient.state());
        return false;
    }
}

void disconnectMQTT() {
    if (mqttClient.connected()) {
        mqttClient.disconnect();
        LOG_INFO("Disconnected from MQTT broker");
        
        // Update display state
        DisplayState displayState = {
            .wifiConnected = WiFi.status() == WL_CONNECTED,
            .apMode = WiFi.getMode() == WIFI_AP,
            .mqttConnected = false,
            .bleConnected = false,
            .ipAddress = WiFi.localIP().toString()
        };
        updateDisplayState(displayState);
    }
}

bool publishMessage(const char* topic, const char* payload) {
    if (!mqttClient.connected()) {
        LOG_WARNING("Cannot publish: Not connected to MQTT broker");
        return false;
    }
    
    String fullTopic = mqttConfig.topicPrefix + "/" + topic;
    LOG_INFO_F("Publishing to %s: %s", fullTopic.c_str(), payload);
    
    return mqttClient.publish(fullTopic.c_str(), payload);
}

bool isConnected() {
    return mqttClient.connected();
}

void handleMQTTLoop() {
    if (!mqttConfig.enabled) {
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
    
    // Try to connect if enabled and WiFi is connected
    if (mqttConfig.enabled && WiFi.status() == WL_CONNECTED) {
        connectMQTT();
    }
    
    LOG_INFO("MQTT client initialized");
}