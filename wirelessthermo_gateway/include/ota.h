#ifndef OTA_H
#define OTA_H

#include <Arduino.h>

// Firmware update over WiFi, uploaded from the web UI (POST /api/update).
//
// The flash has two app slots. An upload is written to the slot that is
// not running; only a complete, verified image is switched to. After the
// restart the new firmware is on trial: it must run for 2 minutes and be
// connected to the home WiFi (when one is configured) before it marks
// itself valid. If it crashes, hangs (loop watchdog) or cannot reach the
// WiFi within 3 minutes, the bootloader goes back to the previous version.

void initOta();        // call at the end of setup()
void handleOtaLoop();  // call from loop()

// Registers POST /api/update on the web server
void setupOtaRoutes();

struct OtaInfo {
    const char* runningPartition;  // "app0" / "app1"
    bool pendingVerify;            // new firmware still on trial
    bool updatePasswordSet;
};
OtaInfo getOtaInfo();

#endif
