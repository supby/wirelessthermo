#include "health.h"
#include "ha.h"
#include "boiler.h"
#include "ble.h"
#include "config.h"
#include "log.h"
#include "mqtt.h"
#include <WiFi.h>

static const unsigned long STATE_INTERVAL_MS = 10000;

static unsigned long lastStatePublish = 0;
static bool forcePublish = true;
static bool pendingDiscovery = false;
static int lastOtOnline = -1;   // -1 = not published yet on this connection
static String lastSignature;

// ---- Identity -------------------------------------------------------------

static String macId() {
    String mac = WiFi.macAddress();  // "AA:BB:CC:DD:EE:FF"
    mac.replace(":", "");
    mac.toLowerCase();
    return mac;
}

static String nodeId() {
    return "wt_" + macId();
}

// ---- Discovery ------------------------------------------------------------

enum Avail : uint8_t { AVAIL_GATEWAY, AVAIL_BOILER };

static void addDevice(JsonObject dev) {
    JsonArray ids = dev.createNestedArray("identifiers");
    ids.add("wirelessthermo_" + macId());
    dev["name"] = "Boiler";
    dev["manufacturer"] = "wirelessthermo";
    dev["model"] = GATEWAY_MODEL;
    dev["sw_version"] = FIRMWARE_VERSION;
    if (WiFi.isConnected()) {
        dev["configuration_url"] = "http://" + WiFi.localIP().toString() + "/";
    }
}

static void addAvailability(JsonDocument& doc, Avail avail) {
    JsonArray a = doc.createNestedArray("availability");
    JsonObject gw = a.createNestedObject();
    gw["topic"] = mqttTopic("status");
    if (avail == AVAIL_BOILER) {
        JsonObject otl = a.createNestedObject();
        otl["topic"] = mqttTopic("boiler/ot");
        doc["availability_mode"] = "all";
    }
}

// Publish one discovery config. `fill` adds the entity-specific keys.
template <typename F>
static void publishEntity(const char* component, const char* key, const char* name, Avail avail, F fill) {
    DynamicJsonDocument doc(2048);
    String uid = nodeId() + "_" + key;

    doc["name"] = name;
    doc["unique_id"] = uid;
    doc["default_entity_id"] = String(component) + ".boiler_" + key;
    addAvailability(doc, avail);
    addDevice(doc.createNestedObject("device"));
    JsonObject origin = doc.createNestedObject("origin");
    origin["name"] = "wirelessthermo_gateway";
    origin["sw_version"] = FIRMWARE_VERSION;

    fill(doc);
    if (doc.overflowed()) {
        LOG_ERROR_F("Discovery JSON for %s overflowed", key);
    }

    String topic = String(HA_DISCOVERY_PREFIX) + "/" + component + "/" + nodeId() + "/" + key + "/config";
    String payload;
    serializeJson(doc, payload);
    if (!publishRaw(topic.c_str(), payload.c_str(), true)) {
        LOG_WARNING_F("Discovery publish failed for %s (%u bytes)", key, payload.length());
    }
}

static void stateSensor(const char* key, const char* name, const char* field, const char* unit,
                        const char* deviceClass, const char* icon, bool diagnostic,
                        Avail avail = AVAIL_BOILER) {
    String stateTopic = mqttTopic("boiler/state");
    publishEntity("sensor", key, name, avail, [&](JsonDocument& d) {
        d["state_topic"] = stateTopic;
        d["value_template"] = String("{{ value_json.") + field + " }}";
        if (unit) d["unit_of_measurement"] = unit;
        if (deviceClass) d["device_class"] = deviceClass;
        if (unit) d["state_class"] = "measurement";
        // Numeric sensor without a unit (fault/diagnostic codes): makes HA
        // treat a JSON null ("None") as unknown instead of the text "None"
        if (!unit && !deviceClass) d["suggested_display_precision"] = 0;
        if (icon) d["icon"] = icon;
        if (diagnostic) d["entity_category"] = "diagnostic";
    });
}

static void binarySensor(const char* key, const char* name, const char* field, const char* deviceClass,
                         const char* icon, bool diagnostic, Avail avail = AVAIL_BOILER) {
    String stateTopic = mqttTopic("boiler/state");
    publishEntity("binary_sensor", key, name, avail, [&](JsonDocument& d) {
        d["state_topic"] = stateTopic;
        d["value_template"] = String("{{ 'ON' if value_json.") + field + " else 'OFF' }}";
        if (deviceClass) d["device_class"] = deviceClass;
        if (icon) d["icon"] = icon;
        if (diagnostic) d["entity_category"] = "diagnostic";
    });
}

static void commandSwitch(const char* key, const char* name, const char* field, const char* cmdSuffix,
                          const char* icon) {
    String stateTopic = mqttTopic("boiler/state");
    String cmdTopic = mqttTopic(cmdSuffix);
    publishEntity("switch", key, name, AVAIL_GATEWAY, [&](JsonDocument& d) {
        d["state_topic"] = stateTopic;
        d["value_template"] = String("{{ 'ON' if value_json.") + field + " else 'OFF' }}";
        d["command_topic"] = cmdTopic;
        d["retain"] = true;   // gateway gets the last command back after a reboot
        d["icon"] = icon;
    });
}

void publishDiscovery() {
    if (!isConnected()) return;
    LOG_INFO("Publishing Home Assistant discovery configs");

    String stateTopic = mqttTopic("boiler/state");

    // Controls (only need the gateway to be online)
    commandSwitch("central_heating", "Central heating", "ch_requested", "boiler/ch/set", "mdi:radiator");
    commandSwitch("hot_water", "Hot water", "dhw_requested", "boiler/dhw/set", "mdi:water-boiler");

    String setpointCmd = mqttTopic("boiler/setpoint/set");
    float maxSp = boilerMaxSetpoint();
    publishEntity("number", "flow_setpoint", "Flow setpoint", AVAIL_GATEWAY, [&](JsonDocument& d) {
        d["state_topic"] = stateTopic;
        d["value_template"] = "{{ value_json.setpoint_requested }}";
        d["command_topic"] = setpointCmd;
        d["retain"] = true;
        d["min"] = boilerMinSetpoint();
        d["max"] = maxSp;
        d["step"] = 0.5;
        d["mode"] = "box";
        d["unit_of_measurement"] = "°C";
        d["device_class"] = "temperature";
        d["icon"] = "mdi:thermometer-water";
    });

    // Outdoor temperature for the heating curve (HA mode): an HA automation
    // copies the outdoor sensor here
    publishEntity("number", "outdoor_temperature", "Outdoor temperature", AVAIL_GATEWAY, [&](JsonDocument& d) {
        d["state_topic"] = stateTopic;
        d["value_template"] = "{{ value_json.outdoor_temp }}";
        d["command_topic"] = mqttTopic("outdoor/set");
        d["min"] = -50;
        d["max"] = 50;
        d["step"] = 0.1;
        d["mode"] = "box";
        d["unit_of_measurement"] = "°C";
        d["device_class"] = "temperature";
        d["icon"] = "mdi:home-thermometer-outline";
    });
    binarySensor("heating_curve", "Flow from heating curve", "curve_active", nullptr, "mdi:chart-bell-curve-cumulative",
                 true, AVAIL_GATEWAY);

    // Measurements from the boiler
    stateSensor("flow_temperature", "Flow temperature", "flow_temp", "°C", "temperature", nullptr, false);
    stateSensor("return_temperature", "Return temperature", "return_temp", "°C", "temperature", nullptr, false);
    stateSensor("hot_water_temperature", "Hot water temperature", "dhw_temp", "°C", "temperature", nullptr, false);
    stateSensor("modulation", "Modulation", "modulation", "%", nullptr, "mdi:fire", false);
    stateSensor("control_setpoint", "Control setpoint", "control_setpoint", "°C", "temperature",
                "mdi:thermometer-chevron-up", false, AVAIL_GATEWAY);
    stateSensor("max_ch_setpoint", "Max CH setpoint", "max_ch_setpoint", "°C", "temperature", nullptr, true);
    stateSensor("fault_flags", "Fault flags", "fault_flags", nullptr, nullptr, "mdi:alert-circle-outline", true);
    stateSensor("oem_fault_code", "OEM fault code", "oem_fault_code", nullptr, nullptr, "mdi:alert-circle-outline", true);
    stateSensor("oem_diagnostic_code", "OEM diagnostic code", "oem_diagnostic_code", nullptr, nullptr,
                "mdi:wrench-outline", true);
    // Control source and the BLE controller's room readings
    publishEntity("sensor", "control_source", "Control source", AVAIL_GATEWAY, [&](JsonDocument& d) {
        d["state_topic"] = stateTopic;
        d["value_template"] = "{{ value_json.control_source }}";
        d["device_class"] = "enum";
        JsonArray opts = d.createNestedArray("options");
        opts.add("home_assistant");
        opts.add("controller");
        d["icon"] = "mdi:thermostat-cog";
    });
    stateSensor("room_temperature", "Room temperature (controller)", "room_temp", "°C", "temperature", nullptr,
                false, AVAIL_GATEWAY);
    stateSensor("room_target", "Room target (controller)", "room_target", "°C", "temperature",
                "mdi:thermometer-check", false, AVAIL_GATEWAY);
    publishEntity("sensor", "last_command_age", "Last command age", AVAIL_GATEWAY, [&](JsonDocument& d) {
        d["state_topic"] = stateTopic;
        d["value_template"] = "{{ value_json.seconds_since_command }}";
        d["unit_of_measurement"] = "s";
        d["device_class"] = "duration";
        d["entity_category"] = "diagnostic";
    });

    // Gateway health (diagnostic)
    stateSensor("free_memory", "Free memory", "heap_free", "kB", "data_size", "mdi:memory", true,
                AVAIL_GATEWAY);
    stateSensor("largest_free_block", "Largest free memory block", "heap_largest", "kB", "data_size",
                "mdi:memory", true, AVAIL_GATEWAY);
    stateSensor("uptime", "Uptime", "uptime", "s", "duration", "mdi:timer-outline", true, AVAIL_GATEWAY);
    publishEntity("sensor", "last_reset", "Last reset reason", AVAIL_GATEWAY, [&](JsonDocument& d) {
        d["state_topic"] = mqttTopic("boiler/state");
        d["value_template"] = "{{ value_json.reset_reason }}";
        d["icon"] = "mdi:restart-alert";
        d["entity_category"] = "diagnostic";
    });

    binarySensor("flame", "Flame", "flame", "heat", "mdi:fire", false);
    binarySensor("ch_active", "Central heating active", "ch_active", "heat", "mdi:radiator", false);
    binarySensor("dhw_active", "Hot water active", "dhw_active", "heat", "mdi:water-boiler", false);
    binarySensor("fault", "Fault", "fault", "problem", nullptr, false);
    binarySensor("failsafe", "Fail-safe active", "failsafe", "problem", "mdi:shield-alert-outline", false,
                 AVAIL_GATEWAY);

    String otTopic = mqttTopic("boiler/ot");
    publishEntity("binary_sensor", "opentherm", "OpenTherm connected", AVAIL_GATEWAY, [&](JsonDocument& d) {
        d["state_topic"] = otTopic;
        d["payload_on"] = "online";
        d["payload_off"] = "offline";
        d["device_class"] = "connectivity";
        d["entity_category"] = "diagnostic";
    });

    // Send state right after discovery so entities don't start as unknown
    requestBoilerStatePublish();
    lastOtOnline = -1;
}

// ---- State ----------------------------------------------------------------

static void setFloat(JsonDocument& doc, const char* key, float v) {
    if (isnan(v)) {
        doc[key] = nullptr;
    } else {
        doc[key] = round(v * 10.0) / 10.0;  // as double: 23.4f would print as 23.39999962
    }
}

static void setCode(JsonDocument& doc, const char* key, int v) {
    if (v < 0) doc[key] = nullptr;
    else doc[key] = v;
}

void publishBoilerState() {
    if (!isConnected()) return;
    BoilerState s = getBoilerState();

    if ((int)s.otOnline != lastOtOnline) {
        lastOtOnline = s.otOnline;
        publishMessage("boiler/ot", s.otOnline ? "online" : "offline", true);
    }

    StaticJsonDocument<1024> doc;
    doc["ot_online"] = s.otOnline;
    doc["ch_requested"] = s.chRequested;
    doc["dhw_requested"] = s.dhwRequested;
    setFloat(doc, "setpoint_requested", s.setpointRequested);
    doc["ch_enabled"] = s.chEnabled;
    doc["dhw_enabled"] = s.dhwEnabled;
    setFloat(doc, "control_setpoint", s.controlSetpoint);
    doc["failsafe"] = s.failsafeActive;
    doc["control_source"] = s.controllerControl ? "controller" : "home_assistant";
    setFloat(doc, "outdoor_temp", s.outdoorTemp);
    doc["curve_active"] = s.curveActive;
    ThermostatData room = getBLEData();
    if (getCurrentConfig().bleEnabled && room.valid) {
        setFloat(doc, "room_temp", room.currentTemp);
        setFloat(doc, "room_target", room.targetTemp);
    } else {
        doc["room_temp"] = nullptr;
        doc["room_target"] = nullptr;
    }
    doc["seconds_since_command"] = s.secondsSinceCommand;
    setFloat(doc, "flow_temp", s.flowTemp);
    setFloat(doc, "return_temp", s.returnTemp);
    setFloat(doc, "dhw_temp", s.dhwTemp);
    setFloat(doc, "modulation", s.modulation);
    setFloat(doc, "max_ch_setpoint", s.maxChSetpoint);
    doc["ch_active"] = s.chActive;
    doc["dhw_active"] = s.dhwActive;
    doc["flame"] = s.flame;
    doc["fault"] = s.fault;
    setCode(doc, "fault_flags", s.faultFlags);
    setCode(doc, "oem_fault_code", s.oemFaultCode);
    setCode(doc, "oem_diagnostic_code", s.oemDiagnosticCode);

    HealthInfo h = getHealth();
    doc["heap_free"] = roundf(h.freeHeap / 102.4f) / 10.0f;      // kB, 1 decimal
    doc["heap_largest"] = roundf(h.largestBlock / 102.4f) / 10.0f;
    doc["uptime"] = h.uptimeSeconds;
    doc["reset_reason"] = h.resetReason;

    char payload[1280];
    serializeJson(doc, payload, sizeof(payload));
    publishMessage("boiler/state", payload, false);
}

void requestBoilerStatePublish() {
    forcePublish = true;
}

// Changes that should reach HA right away (not just every 10 s)
static String stateSignature(const BoilerState& s) {
    char buf[96];
    snprintf(buf, sizeof(buf), "%d%d%d%d%d%d%d%d%d%.1f%.1f",
             s.otOnline, s.chRequested, s.dhwRequested, s.chEnabled, s.failsafeActive,
             s.chActive, s.dhwActive, s.flame, s.fault, s.setpointRequested, s.controlSetpoint);
    return String(buf);
}

void handleHALoop() {
    if (!isConnected()) {
        lastOtOnline = -1;
        return;
    }

    if (pendingDiscovery) {
        pendingDiscovery = false;
        publishDiscovery();
    }

    unsigned long now = millis();
    String sig = stateSignature(getBoilerState());
    if (forcePublish || sig != lastSignature || now - lastStatePublish >= STATE_INTERVAL_MS) {
        forcePublish = false;
        lastSignature = sig;
        lastStatePublish = now;
        publishBoilerState();
    }
}

// ---- Commands -------------------------------------------------------------

static bool parseOnOff(const char* p, bool& out) {
    if (!strcasecmp(p, "ON") || !strcmp(p, "1") || !strcasecmp(p, "true")) {
        out = true;
        return true;
    }
    if (!strcasecmp(p, "OFF") || !strcmp(p, "0") || !strcasecmp(p, "false")) {
        out = false;
        return true;
    }
    return false;
}

void subscribeHATopics() {
    const char* suffixes[] = {"command", "boiler/ch/set", "boiler/dhw/set", "boiler/setpoint/set", "boiler/heartbeat",
                              "outdoor/set"};
    for (const char* sfx : suffixes) {
        subscribeTopic(mqttTopic(sfx).c_str());
    }
    subscribeTopic(HA_DISCOVERY_PREFIX "/status");
}

bool handleHAMessage(const char* topic, const char* payload) {
    // Home Assistant restarted: re-announce entities
    if (!strcmp(topic, HA_DISCOVERY_PREFIX "/status")) {
        // Defer: publishing from inside the callback would overwrite the
        // PubSubClient buffer that `topic` points into
        if (!strcasecmp(payload, "online")) {
            pendingDiscovery = true;
        }
        return true;
    }

    String t(topic);
    bool b;

    if (t == mqttTopic("boiler/ch/set")) {
        if (parseOnOff(payload, b)) boilerSetCH(b);
        else LOG_WARNING_F("Invalid CH payload: %s", payload);
    } else if (t == mqttTopic("boiler/dhw/set")) {
        if (parseOnOff(payload, b)) boilerSetDHW(b);
        else LOG_WARNING_F("Invalid DHW payload: %s", payload);
    } else if (t == mqttTopic("boiler/setpoint/set")) {
        char* end = nullptr;
        float v = strtof(payload, &end);
        if (end != payload) boilerSetSetpoint(v);
        else LOG_WARNING_F("Invalid setpoint payload: %s", payload);
    } else if (t == mqttTopic("outdoor/set")) {
        char* end = nullptr;
        float v = strtof(payload, &end);
        if (end != payload) boilerSetOutdoorTemp(v);
        else LOG_WARNING_F("Invalid outdoor temperature payload: %s", payload);
    } else if (t == mqttTopic("boiler/heartbeat")) {
        boilerHeartbeat();
    } else if (t == mqttTopic("command")) {
        StaticJsonDocument<256> doc;
        if (deserializeJson(doc, payload)) {
            LOG_WARNING_F("Invalid JSON command: %s", payload);
            return true;
        }
        if (doc.containsKey("ch")) boilerSetCH(doc["ch"].as<bool>());
        if (doc.containsKey("dhw")) boilerSetDHW(doc["dhw"].as<bool>());
        if (doc.containsKey("setpoint")) boilerSetSetpoint(doc["setpoint"].as<float>());
        if (doc.containsKey("heartbeat")) boilerHeartbeat();
    } else {
        return false;
    }

    requestBoilerStatePublish();
    return true;
}
