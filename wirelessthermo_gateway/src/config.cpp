#include "config.h"
#include "log.h"
#include <Preferences.h>
#include <SPIFFS.h>
#include <ArduinoJson.h>
#include <mbedtls/sha256.h>

// Settings live in NVS (namespace "wtcfg"). The NVS partition sits at the
// same place in every partition layout, so settings survive firmware
// updates and partition-table changes. Older firmware kept them in
// /config.json on SPIFFS: that file is imported once, on first boot.

static const char* NVS_NAMESPACE = "wtcfg";
static const uint8_t SCHEMA_VERSION = 1;
static const char* LEGACY_CONFIG_FILE = "/config.json";

static Config config;

static void logConfig() {
    LOG_INFO_F("wifiSsid: %s", config.wifiSsid.c_str());
    LOG_INFO_F("mqttServer: %s:%d (enabled: %s)", config.mqttServer.c_str(), config.mqttPort,
               config.mqttEnabled ? "true" : "false");
    LOG_INFO_F("mqttUsername: %s", config.mqttUsername.c_str());
    LOG_INFO_F("mqttTopicPrefix: %s", config.mqttTopicPrefix.c_str());
    LOG_INFO_F("OpenTherm pins: in=%d out=%d", config.otInPin, config.otOutPin);
    LOG_INFO_F("chMaxSetpoint: %.1f, failsafe: %d min -> %.1f C", config.chMaxSetpoint,
               config.failsafeTimeoutMin, config.failsafeSetpoint);
    LOG_INFO_F("bleEnabled: %s, update password %s", config.bleEnabled ? "true" : "false",
               config.updatePasswordHash.isEmpty() ? "not set" : "set");
    LOG_INFO_F("controlSource: %s (controller mode flow %.1f-%.1f C, %.1f C per C)", config.controlSource.c_str(),
               config.bleFlowMin, config.bleFlowMax, config.bleFlowGain);
    LOG_INFO_F("HA mode flow: %s (slope %.2f, shift %.1f C)",
               config.flowFromCurve ? "heating curve from outdoor temperature" : "HA setpoint",
               config.curveSlope, config.curveShift);
}

// NVS keys are limited to 15 characters
static bool loadFromNVS() {
    Preferences prefs;
    if (!prefs.begin(NVS_NAMESPACE, true)) {
        return false;  // namespace doesn't exist yet
    }
    if (prefs.getUChar("schema", 0) == 0) {
        prefs.end();
        return false;
    }
    Config d;  // defaults
    config.wifiSsid = prefs.getString("wifiSsid", d.wifiSsid);
    config.wifiPassword = prefs.getString("wifiPass", d.wifiPassword);
    config.mqttServer = prefs.getString("mqttServer", d.mqttServer);
    config.mqttPort = prefs.getInt("mqttPort", d.mqttPort);
    config.mqttUsername = prefs.getString("mqttUser", d.mqttUsername);
    config.mqttPassword = prefs.getString("mqttPass", d.mqttPassword);
    config.mqttTopicPrefix = prefs.getString("mqttPrefix", d.mqttTopicPrefix);
    config.mqttEnabled = prefs.getBool("mqttEnabled", d.mqttEnabled);
    config.otInPin = prefs.getInt("otInPin", d.otInPin);
    config.otOutPin = prefs.getInt("otOutPin", d.otOutPin);
    config.chMaxSetpoint = prefs.getFloat("chMaxSp", d.chMaxSetpoint);
    config.failsafeTimeoutMin = prefs.getInt("fsTimeoutMin", d.failsafeTimeoutMin);
    config.failsafeSetpoint = prefs.getFloat("fsSetpoint", d.failsafeSetpoint);
    config.bleEnabled = prefs.getBool("bleEnabled", d.bleEnabled);
    config.controlSource = prefs.getString("ctrlSource", d.controlSource);
    config.bleFlowMin = prefs.getFloat("bleFlowMin", d.bleFlowMin);
    config.bleFlowMax = prefs.getFloat("bleFlowMax", d.bleFlowMax);
    config.bleFlowGain = prefs.getFloat("bleFlowGain", d.bleFlowGain);
    config.flowFromCurve = prefs.getBool("flowCurve", d.flowFromCurve);
    config.curveSlope = prefs.getFloat("curveSlope", d.curveSlope);
    config.curveShift = prefs.getFloat("curveShift", d.curveShift);
    config.updatePasswordHash = prefs.getString("updPassHash", d.updatePasswordHash);
    prefs.end();
    return true;
}

bool saveConfiguration(const Config &c) {
    Preferences prefs;
    if (!prefs.begin(NVS_NAMESPACE, false)) {
        LOG_ERROR("Failed to open NVS for writing");
        return false;
    }
    bool ok = true;
    // putString returns 0 for an empty string, so only check the numbers
    prefs.putString("wifiSsid", c.wifiSsid);
    prefs.putString("wifiPass", c.wifiPassword);
    prefs.putString("mqttServer", c.mqttServer);
    ok &= prefs.putInt("mqttPort", c.mqttPort) > 0;
    prefs.putString("mqttUser", c.mqttUsername);
    prefs.putString("mqttPass", c.mqttPassword);
    prefs.putString("mqttPrefix", c.mqttTopicPrefix);
    ok &= prefs.putBool("mqttEnabled", c.mqttEnabled) > 0;
    ok &= prefs.putInt("otInPin", c.otInPin) > 0;
    ok &= prefs.putInt("otOutPin", c.otOutPin) > 0;
    ok &= prefs.putFloat("chMaxSp", c.chMaxSetpoint) > 0;
    ok &= prefs.putInt("fsTimeoutMin", c.failsafeTimeoutMin) > 0;
    ok &= prefs.putFloat("fsSetpoint", c.failsafeSetpoint) > 0;
    ok &= prefs.putBool("bleEnabled", c.bleEnabled) > 0;
    ok &= prefs.putString("ctrlSource", c.controlSource) > 0;
    ok &= prefs.putFloat("bleFlowMin", c.bleFlowMin) > 0;
    ok &= prefs.putFloat("bleFlowMax", c.bleFlowMax) > 0;
    ok &= prefs.putFloat("bleFlowGain", c.bleFlowGain) > 0;
    ok &= prefs.putBool("flowCurve", c.flowFromCurve) > 0;
    ok &= prefs.putFloat("curveSlope", c.curveSlope) > 0;
    ok &= prefs.putFloat("curveShift", c.curveShift) > 0;
    prefs.putString("updPassHash", c.updatePasswordHash);
    ok &= prefs.putUChar("schema", SCHEMA_VERSION) > 0;
    prefs.end();

    if (!ok) {
        LOG_ERROR("Failed to write configuration to NVS");
        return false;
    }
    config = c;
    LOG_INFO("Configuration saved");
    return true;
}

// One-time import of /config.json written by older firmware
static bool migrateFromSPIFFS() {
    if (!SPIFFS.begin(false)) {  // never format: just look
        return false;
    }
    bool migrated = false;
    if (SPIFFS.exists(LEGACY_CONFIG_FILE)) {
        File f = SPIFFS.open(LEGACY_CONFIG_FILE, "r");
        StaticJsonDocument<1024> doc;
        DeserializationError error = f ? deserializeJson(doc, f) : DeserializationError::InvalidInput;
        if (f) f.close();
        if (error) {
            LOG_WARNING_F("Old config.json unreadable (%s), not migrated", error.c_str());
        } else {
            Config c;  // defaults
            c.wifiSsid = doc["wifiSsid"] | "";
            c.wifiPassword = doc["wifiPassword"] | "";
            c.mqttServer = doc["mqttServer"] | "";
            c.mqttPort = doc["mqttPort"] | 1883;
            c.mqttUsername = doc["mqttUsername"] | "";
            c.mqttPassword = doc["mqttPassword"] | "";
            c.mqttTopicPrefix = doc["mqttTopicPrefix"] | "wirelessthermo";
            c.mqttEnabled = doc["mqttEnabled"] | false;
            c.otInPin = doc["otInPin"] | OT_IN_PIN_DEFAULT;
            c.otOutPin = doc["otOutPin"] | OT_OUT_PIN_DEFAULT;
            c.chMaxSetpoint = doc["chMaxSetpoint"] | 75.0f;
            c.failsafeTimeoutMin = doc["failsafeTimeoutMin"] | 15;
            c.failsafeSetpoint = doc["failsafeSetpoint"] | 40.0f;
            c.bleEnabled = doc["bleEnabled"] | false;
            if (saveConfiguration(c)) {
                LOG_INFO("Migrated settings from SPIFFS config.json to NVS");
                migrated = true;
            }
        }
    }
    SPIFFS.end();
    return migrated;
}

Config getCurrentConfig() {
    return config;
}

void initConfig() {
    if (loadFromNVS()) {
        LOG_INFO("Configuration loaded from NVS");
    } else if (migrateFromSPIFFS()) {
        // config already set by saveConfiguration()
    } else {
        LOG_WARNING("No saved configuration, using defaults");
    }
    logConfig();
}

// ---- Update password --------------------------------------------------------

String hashPassword(const String& password) {
    unsigned char digest[32];
    mbedtls_sha256_ret((const unsigned char*)password.c_str(), password.length(), digest, 0);
    char hex[65];
    for (int i = 0; i < 32; i++) sprintf(hex + i * 2, "%02x", digest[i]);
    hex[64] = '\0';
    return String(hex);
}

bool hasUpdatePassword() {
    return !config.updatePasswordHash.isEmpty();
}

bool checkUpdatePassword(const String& password) {
    if (!hasUpdatePassword() || password.isEmpty()) return false;
    String h = hashPassword(password);
    // constant-time compare
    if (h.length() != config.updatePasswordHash.length()) return false;
    uint8_t diff = 0;
    for (size_t i = 0; i < h.length(); i++) diff |= h[i] ^ config.updatePasswordHash[i];
    return diff == 0;
}
