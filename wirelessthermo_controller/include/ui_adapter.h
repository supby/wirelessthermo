#ifndef UI_ADAPTER_H
#define UI_ADAPTER_H

#include <stdint.h>
#include <stdbool.h>

/**
 * UI Abstraction Layer
 * 
 * This header provides a clean interface between application logic (main.cpp)
 * and the generated LVGL UI layer (src/ui/).
 * 
 * After regenerating UI files from SquareLine Studio, only ui_adapter.cpp
 * needs to be reviewed/updated to match any changes in widget names or structure.
 * main.cpp remains untouched.
 */

#ifdef __cplusplus
extern "C" {
#endif

/** Value meaning "no reading" (sensor missing or failed): shown as "--" */
#define UI_VALUE_NONE (-32767)

// --- Initialization ---

/** Initialize the LVGL UI (calls ui_init internally) */
void ui_adapter_init(void);

// --- Display Updates ---

/** Update current temperature display, in tenths of °C (214 -> "21.4°C") */
void ui_adapter_set_current_temp_tenths(int temp_tenths);

/** Update humidity display */
void ui_adapter_set_humidity(int humidity_percent);

/** Update target temperature display */
void ui_adapter_set_target_temp(int temp_celsius);

/** Update thermostat status text and color */
typedef enum {
    UI_STATUS_OFF,
    UI_STATUS_IDLE,
    UI_STATUS_HEATING,
    UI_STATUS_COOLING
} ui_thermostat_status_t;

void ui_adapter_set_status(ui_thermostat_status_t status);

/** Update Bluetooth connection icon */
void ui_adapter_set_bluetooth_status(bool connected);

// --- State Access ---

/** Get the current target temperature (managed by UI button callbacks) */
int ui_adapter_get_target_temp(void);

/** Get the current thermostat mode (0=off, 1=heating, 2=cooling) */
int ui_adapter_get_mode(void);

/** Set target temperature (e.g. from BLE command) */
void ui_adapter_set_target_temp_value(int temp_celsius);

/** Set thermostat mode (e.g. from BLE command) */
void ui_adapter_set_mode(int mode);

// --- LVGL Tick ---

/** Call lv_timer_handler - keeps LVGL running */
void ui_adapter_tick(void);

#ifdef __cplusplus
}
#endif

#endif // UI_ADAPTER_H
