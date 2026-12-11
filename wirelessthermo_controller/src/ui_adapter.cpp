#include "ui_adapter.h"
#include "ui/ui.h"
#include "ui/screens.h"
#include "ui/actions.h"
#include <lvgl.h>
#include <stdio.h>

// --- Internal State ---
static int target_temperature = 22;
static int thermostat_mode = 0; // 0=off, 1=heating, 2=cooling

// Last values shown, so labels are only redrawn when something changes
// (main loop calls the setters every ~5 ms).
static const int UNSET = -32768;
static int shown_current_temp_tenths = UNSET;
static int shown_target_temp = UNSET;
static int shown_humidity = UNSET;
static int shown_status = UNSET;
static int shown_ble = UNSET;
static int shown_mode = UNSET;

// Widgets come from the EEZ Studio project (src/ui/screens.h, `objects`).

static void show_mode(int mode)
{
    if (mode == shown_mode) {
        return;
    }
    shown_mode = mode;
    // OFF / HEAT work as a two-way selector: the highlighted one is the
    // current mode. COOL (only reachable over BLE) highlights neither.
    if (objects.mode_off_button) {
        if (mode == 0) lv_obj_add_state(objects.mode_off_button, LV_STATE_CHECKED);
        else lv_obj_clear_state(objects.mode_off_button, LV_STATE_CHECKED);
    }
    if (objects.mode_heat_button) {
        if (mode == 1) lv_obj_add_state(objects.mode_heat_button, LV_STATE_CHECKED);
        else lv_obj_clear_state(objects.mode_heat_button, LV_STATE_CHECKED);
    }
}

static void show_target(int temp_celsius)
{
    if (temp_celsius == shown_target_temp) {
        return;
    }
    shown_target_temp = temp_celsius;

    if (objects.target_temperature_view) {
        char buf[16];
        snprintf(buf, sizeof(buf), "Target %d°C", temp_celsius);
        lv_label_set_text(objects.target_temperature_view, buf);
    }
    if (objects.target_temperature_setter &&
        lv_arc_get_value(objects.target_temperature_setter) != temp_celsius) {
        // Does not fire LV_EVENT_VALUE_CHANGED, so no feedback loop
        lv_arc_set_value(objects.target_temperature_setter, temp_celsius);
    }
}

// Keep the target inside the arc's range, so arc and label always agree
static int clamp_target(int temp_celsius)
{
    lv_obj_t *arc = objects.target_temperature_setter;
    if (!arc) {
        return temp_celsius;
    }
    int lo = lv_arc_get_min_value(arc);
    int hi = lv_arc_get_max_value(arc);
    if (temp_celsius < lo) return lo;
    if (temp_celsius > hi) return hi;
    return temp_celsius;
}

// --- Initialization ---

void ui_adapter_init(void)
{
    ui_init();
    // The EEZ design has placeholder texts/values; replace them with real state
    target_temperature = clamp_target(target_temperature);
    show_target(target_temperature);
    if (objects.current_temperature_view) {
        lv_label_set_text(objects.current_temperature_view, "--°C");
    }
    show_mode(thermostat_mode);
}

// --- Display Updates ---

void ui_adapter_set_current_temp_tenths(int temp_tenths)
{
    if (temp_tenths == shown_current_temp_tenths) {
        return;
    }
    shown_current_temp_tenths = temp_tenths;

    if (objects.current_temperature_view) {
        char buf[16];
        if (temp_tenths == UI_VALUE_NONE) {
            snprintf(buf, sizeof(buf), "--°C");
        } else {
            // Sign handled separately so -0.5 shows as "-0.5", not "0.5"
            int a = temp_tenths < 0 ? -temp_tenths : temp_tenths;
            snprintf(buf, sizeof(buf), "%s%d.%d°C", temp_tenths < 0 ? "-" : "", a / 10, a % 10);
        }
        lv_label_set_text(objects.current_temperature_view, buf);
    }
}

void ui_adapter_set_humidity(int humidity_percent)
{
    if (humidity_percent == shown_humidity) {
        return;
    }
    shown_humidity = humidity_percent;

    if (objects.humidity_view) {
        char buf[16];
        if (humidity_percent == UI_VALUE_NONE) {
            snprintf(buf, sizeof(buf), "--%% RH");
        } else {
            snprintf(buf, sizeof(buf), "%d%% RH", humidity_percent);
        }
        lv_label_set_text(objects.humidity_view, buf);
    }
}

void ui_adapter_set_target_temp(int temp_celsius)
{
    show_target(temp_celsius);
}

void ui_adapter_set_status(ui_thermostat_status_t status)
{
    if ((int)status == shown_status) {
        return;
    }
    shown_status = (int)status;

    if (!objects.status_view) {
        return;
    }
    const char *text;
    uint32_t color;
    switch (status) {
        case UI_STATUS_HEATING: text = "HEATING"; color = 0xFF6600; break;
        case UI_STATUS_COOLING: text = "COOLING"; color = 0x0066FF; break;
        case UI_STATUS_IDLE:    text = "IDLE";    color = 0x00AA00; break;
        default:                text = "OFF";     color = 0x888888; break;
    }
    lv_label_set_text(objects.status_view, text);
    lv_obj_set_style_text_color(objects.status_view, lv_color_hex(color), LV_PART_MAIN | LV_STATE_DEFAULT);

    // The arc's filled part follows the status: orange while heating,
    // blue when idle or cooling, grey when off
    if (objects.target_temperature_setter) {
        uint32_t arc = status == UI_STATUS_HEATING ? 0xFF6600
                     : status == UI_STATUS_OFF     ? 0x6E6E6E
                     : status == UI_STATUS_COOLING ? 0x0066FF
                                                   : 0x51B3E9;
        lv_obj_set_style_arc_color(objects.target_temperature_setter, lv_color_hex(arc),
                                   LV_PART_INDICATOR | LV_STATE_DEFAULT);
    }
}

void ui_adapter_set_bluetooth_status(bool connected)
{
    if ((int)connected == shown_ble) {
        return;
    }
    shown_ble = (int)connected;

    if (objects.bluetooth_status_view) {
        // Blue when the gateway is connected, dim grey otherwise
        lv_obj_set_style_text_color(objects.bluetooth_status_view,
                                    lv_color_hex(connected ? 0x2196F3 : 0x5A5A5A),
                                    LV_PART_MAIN | LV_STATE_DEFAULT);
    }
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
    target_temperature = clamp_target(temp_celsius);
    show_target(target_temperature);
}

void ui_adapter_set_mode(int mode)
{
    if (mode < 0 || mode > 2) {
        return; // ignore unknown modes (e.g. a bad BLE command)
    }
    thermostat_mode = mode;
    show_mode(mode);
}

// --- UI Actions (called from EEZ-generated UI code) ---

extern "C" void action_target_temperature_changed(lv_event_t *e)
{
    lv_obj_t *arc = lv_event_get_target(e);
    target_temperature = lv_arc_get_value(arc);
    show_target(target_temperature);
}

// Mode selector: the boiler can only heat, so the screen offers OFF and
// HEAT. COOL (2) can still be set over BLE.
extern "C" void action_mode_off_clicked(lv_event_t *e)
{
    (void)e;
    ui_adapter_set_mode(0);
}

extern "C" void action_mode_heat_clicked(lv_event_t *e)
{
    (void)e;
    ui_adapter_set_mode(1);
}

// -/+ buttons: 1 °C steps, clamped to the arc's range
extern "C" void action_target_down_clicked(lv_event_t *e)
{
    (void)e;
    ui_adapter_set_target_temp_value(target_temperature - 1);
}

extern "C" void action_target_up_clicked(lv_event_t *e)
{
    (void)e;
    ui_adapter_set_target_temp_value(target_temperature + 1);
}

// --- LVGL Tick ---

void ui_adapter_tick(void)
{
    lv_timer_handler();
}
