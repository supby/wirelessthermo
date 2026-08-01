// Thermostat Screen Implementation
// Generated for thermostat UI functionality

#include "ui.h"

void ui_ThermostatScreen_screen_init(void)
{
    ui_ThermostatScreen = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_ThermostatScreen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(ui_ThermostatScreen, lv_color_hex(0x1E1E1E), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_ThermostatScreen, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

    // Top Bar
    ui_TopBar = lv_obj_create(ui_ThermostatScreen);
    lv_obj_set_width(ui_TopBar, lv_pct(100));
    lv_obj_set_height(ui_TopBar, 40);
    lv_obj_set_x(ui_TopBar, 0);
    lv_obj_set_y(ui_TopBar, 0);
    lv_obj_set_align(ui_TopBar, LV_ALIGN_TOP_MID);
    lv_obj_clear_flag(ui_TopBar, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(ui_TopBar, lv_color_hex(0x2A2A2A), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_TopBar, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_TopBar, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_TopBar, 5, LV_PART_MAIN | LV_STATE_DEFAULT);

    // Bluetooth Icon
    ui_BluetoothIcon = lv_label_create(ui_TopBar);
    lv_obj_set_width(ui_BluetoothIcon, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_BluetoothIcon, LV_SIZE_CONTENT);
    lv_obj_set_align(ui_BluetoothIcon, LV_ALIGN_LEFT_MID);
    lv_label_set_text(ui_BluetoothIcon, LV_SYMBOL_BLUETOOTH);
    lv_obj_set_style_text_color(ui_BluetoothIcon, lv_color_hex(0x00AAFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_BluetoothIcon, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_BluetoothIcon, &lv_font_montserrat_16, LV_PART_MAIN | LV_STATE_DEFAULT);

    // DateTime Label
    ui_DateTimeLabel = lv_label_create(ui_TopBar);
    lv_obj_set_width(ui_DateTimeLabel, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_DateTimeLabel, LV_SIZE_CONTENT);
    lv_obj_set_align(ui_DateTimeLabel, LV_ALIGN_RIGHT_MID);
    lv_label_set_text(ui_DateTimeLabel, "10/08 20:52");
    lv_obj_set_style_text_color(ui_DateTimeLabel, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_DateTimeLabel, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_DateTimeLabel, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);

    // Current Temperature Display
    ui_CurrentTempLabel = lv_label_create(ui_ThermostatScreen);
    lv_obj_set_width(ui_CurrentTempLabel, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_CurrentTempLabel, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_CurrentTempLabel, -120);
    lv_obj_set_y(ui_CurrentTempLabel, -80);
    lv_obj_set_align(ui_CurrentTempLabel, LV_ALIGN_CENTER);
    lv_label_set_text(ui_CurrentTempLabel, "Current:");
    lv_obj_set_style_text_color(ui_CurrentTempLabel, lv_color_hex(0xCCCCCC), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_CurrentTempLabel, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_CurrentTempLabel, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_CurrentTempValue = lv_label_create(ui_ThermostatScreen);
    lv_obj_set_width(ui_CurrentTempValue, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_CurrentTempValue, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_CurrentTempValue, -120);
    lv_obj_set_y(ui_CurrentTempValue, -50);
    lv_obj_set_align(ui_CurrentTempValue, LV_ALIGN_CENTER);
    lv_label_set_text(ui_CurrentTempValue, "22°C");
    lv_obj_set_style_text_color(ui_CurrentTempValue, lv_color_hex(0x00AAFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_CurrentTempValue, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_CurrentTempValue, &lv_font_montserrat_24, LV_PART_MAIN | LV_STATE_DEFAULT);

    // Target Temperature Display
    ui_TargetTempLabel = lv_label_create(ui_ThermostatScreen);
    lv_obj_set_width(ui_TargetTempLabel, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_TargetTempLabel, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_TargetTempLabel, 120);
    lv_obj_set_y(ui_TargetTempLabel, -80);
    lv_obj_set_align(ui_TargetTempLabel, LV_ALIGN_CENTER);
    lv_label_set_text(ui_TargetTempLabel, "Target:");
    lv_obj_set_style_text_color(ui_TargetTempLabel, lv_color_hex(0xCCCCCC), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_TargetTempLabel, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_TargetTempLabel, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_TargetTempValue = lv_label_create(ui_ThermostatScreen);
    lv_obj_set_width(ui_TargetTempValue, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_TargetTempValue, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_TargetTempValue, 120);
    lv_obj_set_y(ui_TargetTempValue, -50);
    lv_obj_set_align(ui_TargetTempValue, LV_ALIGN_CENTER);
    lv_label_set_text(ui_TargetTempValue, "24°C");
    lv_obj_set_style_text_color(ui_TargetTempValue, lv_color_hex(0xFF6600), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_TargetTempValue, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_TargetTempValue, &lv_font_montserrat_24, LV_PART_MAIN | LV_STATE_DEFAULT);

    // Temperature Control Buttons
    ui_TempUpButton = lv_btn_create(ui_ThermostatScreen);
    lv_obj_set_width(ui_TempUpButton, 80);
    lv_obj_set_height(ui_TempUpButton, 50);
    lv_obj_set_x(ui_TempUpButton, 120);
    lv_obj_set_y(ui_TempUpButton, -10);
    lv_obj_set_align(ui_TempUpButton, LV_ALIGN_CENTER);
    lv_obj_add_flag(ui_TempUpButton, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
    lv_obj_clear_flag(ui_TempUpButton, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(ui_TempUpButton, lv_color_hex(0x4CAF50), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_TempUpButton, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_TempUpButton, lv_color_hex(0x45A049), LV_PART_MAIN | LV_STATE_PRESSED);

    ui_TempUpLabel = lv_label_create(ui_TempUpButton);
    lv_obj_set_width(ui_TempUpLabel, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_TempUpLabel, LV_SIZE_CONTENT);
    lv_obj_set_align(ui_TempUpLabel, LV_ALIGN_CENTER);
    lv_label_set_text(ui_TempUpLabel, "+");
    lv_obj_set_style_text_color(ui_TempUpLabel, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_TempUpLabel, &lv_font_montserrat_24, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_TempDownButton = lv_btn_create(ui_ThermostatScreen);
    lv_obj_set_width(ui_TempDownButton, 80);
    lv_obj_set_height(ui_TempDownButton, 50);
    lv_obj_set_x(ui_TempDownButton, 120);
    lv_obj_set_y(ui_TempDownButton, 50);
    lv_obj_set_align(ui_TempDownButton, LV_ALIGN_CENTER);
    lv_obj_add_flag(ui_TempDownButton, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
    lv_obj_clear_flag(ui_TempDownButton, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(ui_TempDownButton, lv_color_hex(0xF44336), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_TempDownButton, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_TempDownButton, lv_color_hex(0xD32F2F), LV_PART_MAIN | LV_STATE_PRESSED);

    ui_TempDownLabel = lv_label_create(ui_TempDownButton);
    lv_obj_set_width(ui_TempDownLabel, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_TempDownLabel, LV_SIZE_CONTENT);
    lv_obj_set_align(ui_TempDownLabel, LV_ALIGN_CENTER);
    lv_label_set_text(ui_TempDownLabel, "-");
    lv_obj_set_style_text_color(ui_TempDownLabel, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_TempDownLabel, &lv_font_montserrat_24, LV_PART_MAIN | LV_STATE_DEFAULT);

    // Status Display
    ui_ThermostatStatus = lv_label_create(ui_ThermostatScreen);
    lv_obj_set_width(ui_ThermostatStatus, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_ThermostatStatus, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_ThermostatStatus, -120);
    lv_obj_set_y(ui_ThermostatStatus, 20);
    lv_obj_set_align(ui_ThermostatStatus, LV_ALIGN_CENTER);
    lv_label_set_text(ui_ThermostatStatus, "HEATING");
    lv_obj_set_style_text_color(ui_ThermostatStatus, lv_color_hex(0xFF6600), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_ThermostatStatus, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_ThermostatStatus, &lv_font_montserrat_16, LV_PART_MAIN | LV_STATE_DEFAULT);

    // Humidity Display
    ui_HumidityLabel = lv_label_create(ui_ThermostatScreen);
    lv_obj_set_width(ui_HumidityLabel, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_HumidityLabel, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_HumidityLabel, -120);
    lv_obj_set_y(ui_HumidityLabel, 60);
    lv_obj_set_align(ui_HumidityLabel, LV_ALIGN_CENTER);
    lv_label_set_text(ui_HumidityLabel, "Humidity: 45%");
    lv_obj_set_style_text_color(ui_HumidityLabel, lv_color_hex(0x00AAFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui_HumidityLabel, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_HumidityLabel, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);

    // Add event callbacks
    lv_obj_add_event_cb(ui_TempUpButton, ui_event_TempUp, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_TempDownButton, ui_event_TempDown, LV_EVENT_ALL, NULL);
}
