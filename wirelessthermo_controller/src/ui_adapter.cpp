#include "ui_adapter.h"
#include "ui.h"
#include <lvgl.h>
#include <stdio.h>

// --- Initialization ---

void ui_adapter_init(void)
{
    ui_init();
}

// --- Display Updates ---

void ui_adapter_set_current_temp(int temp_celsius)
{
    if (ui_CurrentTempValue != NULL) {
        char buf[16];
        snprintf(buf, sizeof(buf), "%d\xC2\xB0""C", temp_celsius);
        lv_label_set_text(ui_CurrentTempValue, buf);
    }
}

void ui_adapter_set_humidity(int humidity_percent)
{
    if (ui_HumidityLabel != NULL) {
        char buf[16];
        snprintf(buf, sizeof(buf), "Humidity: %d%%", humidity_percent);
        lv_label_set_text(ui_HumidityLabel, buf);
    }
}

void ui_adapter_set_target_temp(int temp_celsius)
{
    if (ui_TargetTempValue != NULL) {
        char buf[16];
        snprintf(buf, sizeof(buf), "%d\xC2\xB0""C", temp_celsius);
        lv_label_set_text(ui_TargetTempValue, buf);
    }
}

void ui_adapter_set_status(ui_thermostat_status_t status)
{
    if (ui_ThermostatStatus == NULL) return;

    switch (status) {
        case UI_STATUS_OFF:
            lv_label_set_text(ui_ThermostatStatus, "OFF");
            lv_obj_set_style_text_color(ui_ThermostatStatus, lv_color_hex(0x888888), LV_PART_MAIN | LV_STATE_DEFAULT);
            break;
        case UI_STATUS_IDLE:
            lv_label_set_text(ui_ThermostatStatus, "IDLE");
            lv_obj_set_style_text_color(ui_ThermostatStatus, lv_color_hex(0x00AA00), LV_PART_MAIN | LV_STATE_DEFAULT);
            break;
        case UI_STATUS_HEATING:
            lv_label_set_text(ui_ThermostatStatus, "HEATING");
            lv_obj_set_style_text_color(ui_ThermostatStatus, lv_color_hex(0xFF6600), LV_PART_MAIN | LV_STATE_DEFAULT);
            break;
        case UI_STATUS_COOLING:
            lv_label_set_text(ui_ThermostatStatus, "COOLING");
            lv_obj_set_style_text_color(ui_ThermostatStatus, lv_color_hex(0x0066FF), LV_PART_MAIN | LV_STATE_DEFAULT);
            break;
    }
}

void ui_adapter_set_bluetooth_status(bool connected)
{
    ui_update_bluetooth_status(connected);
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
    ui_adapter_set_target_temp(temp_celsius);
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
