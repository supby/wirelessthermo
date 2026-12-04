#ifndef HEALTH_H
#define HEALTH_H

#include <Arduino.h>

// Gateway health: heap usage, uptime and reset reason.
//
// The gateway runs for weeks, so a slow memory leak or heap fragmentation
// would eventually starve the WiFi stack (pages served half-way, MQTT
// drops). handleHealthLoop() samples the heap every 10 s, logs it every
// 10 minutes, and restarts the gateway cleanly if memory stays critically
// low for a minute.

struct HealthInfo {
    uint32_t freeHeap;      // bytes free now
    uint32_t minFreeHeap;   // lowest free heap since boot
    uint32_t largestBlock;  // largest single allocation possible now
    uint32_t uptimeSeconds;
    const char* resetReason;
};

void initHealth();
void handleHealthLoop();
HealthInfo getHealth();

#endif
