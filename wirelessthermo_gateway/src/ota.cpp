#include "ota.h"
#include "config.h"
#include "log.h"
#include "webserver.h"
#include <Update.h>
#include <WiFi.h>
#include <esp_ota_ops.h>
#include <esp_task_wdt.h>
#include <sdkconfig.h>

static const uint32_t LOOP_WDT_TIMEOUT_S = 60;          // main loop must not block longer than this
static const unsigned long TRIAL_MIN_RUN_MS = 120000;   // new firmware: run 2 min ...
static const unsigned long TRIAL_WIFI_DEADLINE_MS = 180000;  // ... and be on WiFi within 3 min

static bool pendingVerify = false;

// Tell the Arduino core not to mark a freshly updated app valid at boot:
// handleOtaLoop() decides after the trial period.
extern "C" bool verifyRollbackLater() {
    return true;
}

static const char* runningLabel() {
    const esp_partition_t* p = esp_ota_get_running_partition();
    return p ? p->label : "?";
}

OtaInfo getOtaInfo() {
    return OtaInfo{runningLabel(), pendingVerify, hasUpdatePassword()};
}

void initOta() {
    esp_ota_img_states_t state;
    const esp_partition_t* running = esp_ota_get_running_partition();
    if (running && esp_ota_get_state_partition(running, &state) == ESP_OK &&
        state == ESP_OTA_IMG_PENDING_VERIFY) {
        pendingVerify = true;
        LOG_WARNING_F("New firmware on trial (running from %s): needs 2 min uptime and WiFi, "
                      "otherwise the previous version is restored", running->label);
    } else {
        // Flashed over USB, or already verified: nothing to check. Calling
        // this is harmless and covers a USB-flashed image.
        esp_ota_mark_app_valid_cancel_rollback();
        LOG_INFO_F("Running firmware from %s", runningLabel());
    }

    // Loop watchdog: if the main loop blocks for 60 s the ESP32 restarts
    // (and an untested update is rolled back). The core's default task
    // watchdog timeout is only 5 s, too short for an MQTT connect.
    esp_task_wdt_init(LOOP_WDT_TIMEOUT_S, true);
    enableLoopWDT();
}

void handleOtaLoop() {
#ifdef OTA_TEST_CRASH_AFTER_MS
    // Test build only (-DOTA_TEST_CRASH_AFTER_MS=20000): crash on purpose to
    // check that an update that doesn't run is rolled back
    if (millis() > OTA_TEST_CRASH_AFTER_MS) {
        LOG_ERROR("OTA_TEST_CRASH_AFTER_MS: crashing on purpose");
        delay(100);
        abort();
    }
#endif
    if (!pendingVerify) return;

    unsigned long now = millis();
    bool wifiConfigured = !getCurrentConfig().wifiSsid.isEmpty();
    bool wifiOk = !wifiConfigured || WiFi.status() == WL_CONNECTED;

    if (now >= TRIAL_MIN_RUN_MS && wifiOk) {
        if (esp_ota_mark_app_valid_cancel_rollback() == ESP_OK) {
            pendingVerify = false;
            LOG_INFO("New firmware verified (2 min uptime, WiFi connected): update kept");
        }
    } else if (now >= TRIAL_WIFI_DEADLINE_MS && !wifiOk) {
        LOG_ERROR("New firmware could not connect to WiFi within 3 min: rolling back");
        delay(200);
        esp_ota_mark_app_invalid_rollback_and_reboot();
    }
}

// ---- Upload ---------------------------------------------------------------

static bool uploadAuthorized = false;
static String uploadError;
static size_t uploadSize = 0;

// Image header: byte 0 = 0xE9 magic, bytes 12-13 = chip id
static bool checkImageHeader(const uint8_t* data, size_t len) {
    if (len < 16 || data[0] != 0xE9) {
        uploadError = "Not an ESP32 firmware image (.bin)";
        return false;
    }
    uint16_t chipId = data[12] | (data[13] << 8);
    if (chipId != CONFIG_IDF_FIRMWARE_CHIP_ID) {
        uploadError = "This firmware is built for a different chip (" + String(chipId) +
                      "), this gateway is chip " + String(CONFIG_IDF_FIRMWARE_CHIP_ID);
        return false;
    }
    return true;
}

static void handleUpload() {
    WebServer& server = getWebServer();
    HTTPUpload& up = server.upload();
    esp_task_wdt_reset();  // an upload takes ~20-40 s inside one loop pass

    if (up.status == UPLOAD_FILE_START) {
        uploadError = "";
        uploadSize = 0;
        uploadAuthorized = false;
        if (!hasUpdatePassword()) {
            uploadError = "Set an update password in Settings first";
        } else if (!checkUpdatePassword(server.header("X-Update-Password"))) {
            uploadError = "Wrong update password";
            LOG_WARNING("Firmware upload rejected: wrong password");
        } else if (pendingVerify) {
            uploadError = "The current firmware is still on trial, try again in a few minutes";
        } else {
            uploadAuthorized = true;
            LOG_INFO_F("Firmware upload started: %s", up.filename.c_str());
        }
        return;
    }

    if (!uploadAuthorized || !uploadError.isEmpty()) return;

    if (up.status == UPLOAD_FILE_WRITE) {
        if (uploadSize == 0) {
            if (!checkImageHeader(up.buf, up.currentSize)) {
                LOG_WARNING_F("Firmware upload rejected: %s", uploadError.c_str());
                return;
            }
            if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH)) {
                uploadError = String("Update start failed: ") + Update.errorString();
                return;
            }
        }
        if (Update.write(up.buf, up.currentSize) != up.currentSize) {
            uploadError = String("Write failed: ") + Update.errorString();
            Update.abort();
            return;
        }
        uploadSize += up.currentSize;
    } else if (up.status == UPLOAD_FILE_END) {
        if (uploadSize == 0) {
            uploadError = "Empty file";
        } else if (!Update.end(true)) {  // verifies the image and sets the boot slot
            uploadError = String("Verification failed: ") + Update.errorString();
        } else {
            LOG_INFO_F("Firmware upload complete: %u bytes", (unsigned)uploadSize);
        }
    } else if (up.status == UPLOAD_FILE_ABORTED) {
        if (uploadSize > 0) Update.abort();
        uploadError = "Upload aborted";
    }
}

static void handleUploadDone() {
    WebServer& server = getWebServer();
    if (!uploadError.isEmpty() || !uploadAuthorized) {
        if (uploadError.isEmpty()) uploadError = "Upload not accepted";
        int code = uploadError.startsWith("Wrong") ? 403 : 400;
        String body = "{\"status\":\"error\",\"message\":\"" + uploadError + "\"}";
        server.send(code, "application/json", body);
        return;
    }
    server.send(200, "application/json",
                "{\"status\":\"success\",\"message\":\"Firmware updated, restarting\"}");
    LOG_INFO("Restarting into the new firmware");
    delay(500);
    ESP.restart();
}

void setupOtaRoutes() {
    WebServer& server = getWebServer();
    server.on("/api/update", HTTP_POST, handleUploadDone, handleUpload);
}
