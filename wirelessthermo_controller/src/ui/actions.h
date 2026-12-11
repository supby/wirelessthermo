#ifndef EEZ_LVGL_UI_EVENTS_H
#define EEZ_LVGL_UI_EVENTS_H

#include <lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

extern void action_target_temperature_changed(lv_event_t * e);
extern void action_mode_off_clicked(lv_event_t * e);
extern void action_mode_heat_clicked(lv_event_t * e);
extern void action_target_down_clicked(lv_event_t * e);
extern void action_target_up_clicked(lv_event_t * e);

#ifdef __cplusplus
}
#endif

#endif /*EEZ_LVGL_UI_EVENTS_H*/