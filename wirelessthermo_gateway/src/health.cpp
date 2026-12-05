#include "health.h"
#include "log.h"
#include <esp_system.h>
#include <esp_timer.h>

static const unsigned long SAMPLE_INTERVAL_MS = 10000;   // heap check every 10 s
static const unsigned long LOG_INTERVAL_MS = 600000;     // heap log every 10 min
static const uint32_t LOW_FREE_HEAP = 20 * 1024;         // below this ...
static const uint32_t LOW_LARGEST_BLOCK = 8 * 1024;      // ... or this, memory is critical
static const uint8_t LOW_SAMPLES_BEFORE_RESTART = 6;     // critical for 1 minute -> restart

static const char* resetReasonText(esp_reset_reason_t r) {
    switch (r) {
        case ESP_RST_POWERON:   return "power-on";
        case ESP_RST_EXT:       return "external reset";
        case ESP_RST_SW:        return "software restart";
        case ESP_RST_PANIC:     return "crash (panic)";
        case ESP_RST_INT_WDT:   return "interrupt watchdog";
        case ESP_RST_TASK_WDT:  return "task watchdog";
        case ESP_RST_WDT:       return "reset button or watchdog";  // ESP32 reports the EN button as RTCWDT_RTC_RESET
        case ESP_RST_DEEPSLEEP: return "deep sleep";
        case ESP_RST_BROWNOUT:  return "brownout (power dip)";
        case ESP_RST_SDIO:      return "SDIO";
        default:                return "unknown";
    }
}

static const char* resetReason = "unknown";

HealthInfo getHealth() {
    HealthInfo h;
    h.freeHeap = ESP.getFreeHeap();
    h.minFreeHeap = ESP.getMinFreeHeap();
    h.largestBlock = ESP.getMaxAllocHeap();
    h.uptimeSeconds = (uint32_t)(esp_timer_get_time() / 1000000ULL);
    h.resetReason = resetReason;
    return h;
}

static void logHeap(const char* prefix) {
    HealthInfo h = getHealth();
    LOG_INFO_F("%sheap free %u B, min %u B, largest block %u B, uptime %u s",
               prefix, h.freeHeap, h.minFreeHeap, h.largestBlock, h.uptimeSeconds);
}

void initHealth() {
    resetReason = resetReasonText(esp_reset_reason());
    LOG_INFO_F("Last reset: %s", resetReason);
    logHeap("Boot: ");
}

void handleHealthLoop() {
    static unsigned long lastSample = 0;
    static unsigned long lastLog = 0;
    static uint8_t lowSamples = 0;

    unsigned long now = millis();
    if (now - lastSample < SAMPLE_INTERVAL_MS) return;
    lastSample = now;

    uint32_t freeHeap = ESP.getFreeHeap();
    uint32_t largest = ESP.getMaxAllocHeap();

    if (freeHeap < LOW_FREE_HEAP || largest < LOW_LARGEST_BLOCK) {
        lowSamples++;
        LOG_WARNING_F("Low memory: heap free %u B, largest block %u B (%u/%u)",
                      freeHeap, largest, lowSamples, LOW_SAMPLES_BEFORE_RESTART);
        if (lowSamples >= LOW_SAMPLES_BEFORE_RESTART) {
            LOG_ERROR("Memory critically low for 1 minute, restarting the gateway");
            delay(200);
            ESP.restart();
        }
    } else {
        lowSamples = 0;
    }

    if (now - lastLog >= LOG_INTERVAL_MS) {
        lastLog = now;
        logHeap("");
    }
}
