#include "ui_adapter.h"
#include "ui/ui.h"
#include <lvgl.h>
#include <stdio.h>

// --- Internal State ---
static int target_temperature = 22;
static int thermostat_mode = 0; // 0=off, 1=heating, 2=cooling

// --- LVGL Widget References ---
// TODO: Assign these once the UI is designed in EEZ Studio
// static lv_obj_t *ui_CurrentTempValue = NULL;
// static lv_obj_t *ui_HumidityLabel = NULL;
// static lv_obj_t *ui_TargetTempValue = NULL;
// static lv_obj_t *ui_ThermostatStatus = NULL;
// static lv_obj_t *ui_BluetoothIcon = NULL;

// --- Initialization ---

void ui_adapter_init(void)
{
    ui_init();
}

// --- Display Updates ---

void ui_adapter_set_current_temp(int temp_celsius)
{
    // TODO: update label once UI is designed
}

void ui_adapter_set_humidity(int humidity_percent)
{
    // TODO: update label once UI is designed
}

void ui_adapter_set_target_temp(int temp_celsius)
{
    // TODO: update label once UI is designed
}

void ui_adapter_set_status(ui_thermostat_status_t status)
{
    // TODO: update label once UI is designed
}

void ui_adapter_set_bluetooth_status(bool connected)
{
    // TODO: update icon once UI is designed
}

// --- State Access ---

int ui_adapter_get_target_temp(void)
{
    return target_temperature;
}

int ui_adapter_get_mode(void)
{
    return thermostat_mode;
}

void ui_adapter_set_target_temp_value(int temp_celsius)
{
    target_temperature = temp_celsius;
}

void ui_adapter_set_mode(int mode)
{
    thermostat_mode = mode;
}

// --- LVGL Tick ---

void ui_adapter_tick(void)
{
    lv_timer_handler();
}
