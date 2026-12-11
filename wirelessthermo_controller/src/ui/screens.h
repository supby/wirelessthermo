#ifndef EEZ_LVGL_UI_SCREENS_H
#define EEZ_LVGL_UI_SCREENS_H

#include <lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

// Screens

enum ScreensEnum {
    _SCREEN_ID_FIRST = 1,
    SCREEN_ID_MAIN = 1,
    _SCREEN_ID_LAST = 1
};

typedef struct _objects_t {
    lv_obj_t *main;
    lv_obj_t *bluetooth_status_view;
    lv_obj_t *humidity_view;
    lv_obj_t *target_temperature_setter;
    lv_obj_t *room_caption_view;
    lv_obj_t *current_temperature_view;
    lv_obj_t *target_temperature_view;
    lv_obj_t *status_view;
    lv_obj_t *mode_caption_view;
    lv_obj_t *mode_off_button;
    lv_obj_t *mode_off_button_label;
    lv_obj_t *mode_heat_button;
    lv_obj_t *mode_heat_button_label;
    lv_obj_t *target_caption_view;
    lv_obj_t *target_down_button;
    lv_obj_t *target_down_button_label;
    lv_obj_t *target_up_button;
    lv_obj_t *target_up_button_label;
} objects_t;

extern objects_t objects;

void create_screen_main();
void tick_screen_main();

void tick_screen_by_id(enum ScreensEnum screenId);
void tick_screen(int screen_index);

void create_screens();

#ifdef __cplusplus
}
#endif

#endif /*EEZ_LVGL_UI_SCREENS_H*/