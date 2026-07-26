/**
 * @file main_simulator.cpp
 * LVGL SDL2 Simulator for Thermostat UI
 */

#include <SDL.h>
#include <lvgl.h>
#include <stdio.h>
#include <unistd.h>
#include <pthread.h>
#include <time.h>
#include <sys/time.h>

// Include UI files
extern "C" {
#include "ui.h"
}

// Global variables (matching the ESP32 version)
int led = 0;
extern int target_temperature;
extern int thermostat_mode;

// Simulator settings
#define WINDOW_WIDTH  480
#define WINDOW_HEIGHT 320
#define DISP_BUF_SIZE (WINDOW_WIDTH * WINDOW_HEIGHT)

// SDL and LVGL variables
static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Texture *texture;
static uint32_t *tft_fb;
static lv_disp_draw_buf_t disp_buf;
static lv_color_t *buf1_1;
static lv_disp_drv_t disp_drv;
static lv_indev_drv_t indev_drv;

// Timing
static uint32_t tick_thread_active = 1;

/**
 * Get current time in milliseconds
 */
static uint32_t millis(void)
{
    struct timeval tv_now;
    gettimeofday(&tv_now, NULL);
    uint64_t time_ms = (tv_now.tv_sec * 1000) + (tv_now.tv_usec / 1000);
    return (uint32_t)time_ms;
}

/**
 * Tick thread for LVGL
 */
static void *tick_thread(void *data)
{
    (void)data;
    
    while(tick_thread_active) {
        usleep(5000);   // Sleep for 5ms
        lv_tick_inc(5); // Increment LVGL tick by 5ms
    }
    
    return NULL;
}

/**
 * Display flush callback
 */
static void sdl_display_flush(lv_disp_drv_t *disp_drv, const lv_area_t *area, lv_color_t *color_p)
{
    lv_coord_t hres = disp_drv->hor_res;
    lv_coord_t vres = disp_drv->ver_res;

    // Convert LVGL color format to SDL format
    for(lv_coord_t y = area->y1; y <= area->y2; y++) {
        for(lv_coord_t x = area->x1; x <= area->x2; x++) {
            uint32_t *pixel = &tft_fb[y * hres + x];
            lv_color_t *color = &color_p[(y - area->y1) * (area->x2 - area->x1 + 1) + (x - area->x1)];
            
            // Convert RGB565 to RGB888
            *pixel = SDL_MapRGB(SDL_AllocFormat(SDL_PIXELFORMAT_RGB888),
                               LV_COLOR_GET_R(*color) << 3,
                               LV_COLOR_GET_G(*color) << 2,
                               LV_COLOR_GET_B(*color) << 3);
        }
    }

    // Update SDL texture
    SDL_UpdateTexture(texture, NULL, tft_fb, WINDOW_WIDTH * sizeof(uint32_t));
    SDL_RenderClear(renderer);
    SDL_RenderCopy(renderer, texture, NULL, NULL);
    SDL_RenderPresent(renderer);

    lv_disp_flush_ready(disp_drv);
}

/**
 * Input device read callback
 */
static void sdl_mouse_read(lv_indev_drv_t *indev_drv, lv_indev_data_t *data)
{
    static int32_t last_x = 0;
    static int32_t last_y = 0;

    int mouse_x, mouse_y;
    uint32_t mouse_state = SDL_GetMouseState(&mouse_x, &mouse_y);

    if(mouse_state & SDL_BUTTON_LMASK) {
        data->state = LV_INDEV_STATE_PR;
        last_x = mouse_x;
        last_y = mouse_y;
    } else {
        data->state = LV_INDEV_STATE_REL;
    }

    data->point.x = last_x;
    data->point.y = last_y;
}

/**
 * Initialize SDL
 */
static int sdl_init(void)
{
    if(SDL_Init(SDL_INIT_VIDEO) < 0) {
        printf("SDL could not initialize! SDL_Error: %s\n", SDL_GetError());
        return -1;
    }

    window = SDL_CreateWindow("LVGL Thermostat Simulator",
                             SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
                             WINDOW_WIDTH, WINDOW_HEIGHT,
                             SDL_WINDOW_SHOWN);
    if(window == NULL) {
        printf("Window could not be created! SDL_Error: %s\n", SDL_GetError());
        return -1;
    }

    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if(renderer == NULL) {
        printf("Renderer could not be created! SDL_Error: %s\n", SDL_GetError());
        return -1;
    }

    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB888,
                               SDL_TEXTUREACCESS_STREAMING,
                               WINDOW_WIDTH, WINDOW_HEIGHT);
    if(texture == NULL) {
        printf("Texture could not be created! SDL_Error: %s\n", SDL_GetError());
        return -1;
    }

    // Allocate framebuffer
    tft_fb = (uint32_t*)malloc(DISP_BUF_SIZE * sizeof(uint32_t));
    if(tft_fb == NULL) {
        printf("Failed to allocate framebuffer memory!\n");
        return -1;
    }

    return 0;
}

/**
 * Initialize LVGL
 */
static void lvgl_init(void)
{
    lv_init();

    // Initialize display buffer
    buf1_1 = (lv_color_t*)malloc(DISP_BUF_SIZE * sizeof(lv_color_t));
    lv_disp_draw_buf_init(&disp_buf, buf1_1, NULL, DISP_BUF_SIZE);

    // Initialize display driver
    lv_disp_drv_init(&disp_drv);
    disp_drv.draw_buf = &disp_buf;
    disp_drv.flush_cb = sdl_display_flush;
    disp_drv.hor_res = WINDOW_WIDTH;
    disp_drv.ver_res = WINDOW_HEIGHT;
    lv_disp_drv_register(&disp_drv);

    // Initialize input device driver
    lv_indev_drv_init(&indev_drv);
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = sdl_mouse_read;
    lv_indev_drv_register(&indev_drv);
}

/**
 * Update top bar with current datetime and Bluetooth status
 */
static void update_top_bar(void)
{
    static uint32_t last_datetime_update = 0;
    static uint32_t last_bluetooth_update = 0;
    static bool bluetooth_connected = true;
    
    uint32_t now = millis();
    
    // Update datetime every 30 seconds
    if(now - last_datetime_update > 30000) {
        last_datetime_update = now;
        
        time_t rawtime;
        struct tm * timeinfo;
        char datetime_buffer[32];
        
        time(&rawtime);
        timeinfo = localtime(&rawtime);
        
        // Format: DD/MM HH:MM
        strftime(datetime_buffer, sizeof(datetime_buffer), "%d/%m %H:%M", timeinfo);
        ui_update_datetime(datetime_buffer);
    }
    
    // Toggle Bluetooth status every 10 seconds for demonstration
    if(now - last_bluetooth_update > 10000) {
        last_bluetooth_update = now;
        bluetooth_connected = !bluetooth_connected;
        ui_update_bluetooth_status(bluetooth_connected);
    }
}

/**
 * Simulate sensor readings
 */
static void simulate_sensors(void)
{
    static uint32_t last_update = 0;
    static int current_temp = 20;
    static int current_humidity = 45;
    
    uint32_t now = millis();
    
    // Update every 2 seconds
    if(now - last_update > 2000) {
        last_update = now;
        
        // Simulate temperature changes based on thermostat mode
        if(thermostat_mode == 1 && led) { // Heating and active
            if(current_temp < target_temperature) {
                current_temp++;
            }
        } else if(thermostat_mode == 2 && led) { // Cooling and active
            if(current_temp > target_temperature) {
                current_temp--;
            }
        } else {
            // Natural temperature drift
            if(current_temp > 18) current_temp--;
            else if(current_temp < 25) current_temp++;
        }
        
        // Simulate humidity changes
        current_humidity += (rand() % 3) - 1; // Random change -1, 0, +1
        if(current_humidity < 30) current_humidity = 30;
        if(current_humidity > 70) current_humidity = 70;
        
        // Update UI
        char buffer[32];
        
        if(ui_CurrentTempValue != NULL) {
            snprintf(buffer, sizeof(buffer), "%d°C", current_temp);
            lv_label_set_text(ui_CurrentTempValue, buffer);
        }
        
        if(ui_HumidityLabel != NULL) {
            snprintf(buffer, sizeof(buffer), "Humidity: %d%%", current_humidity);
            lv_label_set_text(ui_HumidityLabel, buffer);
        }
        
        // Thermostat control logic
        if(thermostat_mode == 1) { // Heating mode
            if(current_temp < target_temperature) {
                led = 1;
                if(ui_ThermostatStatus != NULL) {
                    lv_label_set_text(ui_ThermostatStatus, "HEATING");
                    lv_obj_set_style_text_color(ui_ThermostatStatus, lv_color_hex(0xFF6600), LV_PART_MAIN | LV_STATE_DEFAULT);
                }
            } else {
                led = 0;
                if(ui_ThermostatStatus != NULL) {
                    lv_label_set_text(ui_ThermostatStatus, "IDLE");
                    lv_obj_set_style_text_color(ui_ThermostatStatus, lv_color_hex(0x00AA00), LV_PART_MAIN | LV_STATE_DEFAULT);
                }
            }
        } else if(thermostat_mode == 2) { // Cooling mode
            if(current_temp > target_temperature) {
                led = 1;
                if(ui_ThermostatStatus != NULL) {
                    lv_label_set_text(ui_ThermostatStatus, "COOLING");
                    lv_obj_set_style_text_color(ui_ThermostatStatus, lv_color_hex(0x0066FF), LV_PART_MAIN | LV_STATE_DEFAULT);
                }
            } else {
                led = 0;
                if(ui_ThermostatStatus != NULL) {
                    lv_label_set_text(ui_ThermostatStatus, "IDLE");
                    lv_obj_set_style_text_color(ui_ThermostatStatus, lv_color_hex(0x00AA00), LV_PART_MAIN | LV_STATE_DEFAULT);
                }
            }
        } else { // Off mode
            led = 0;
            if(ui_ThermostatStatus != NULL) {
                lv_label_set_text(ui_ThermostatStatus, "OFF");
                lv_obj_set_style_text_color(ui_ThermostatStatus, lv_color_hex(0x888888), LV_PART_MAIN | LV_STATE_DEFAULT);
            }
        }
        
        printf("Temp: %d°C, Target: %d°C, Mode: %d, LED: %d, Humidity: %d%%\n", 
               current_temp, target_temperature, thermostat_mode, led, current_humidity);
    }
}

/**
 * Main function
 */
int main(int argc, char *argv[])
{
    (void)argc;
    (void)argv;

    printf("Starting LVGL Thermostat Simulator...\n");

    // Initialize SDL
    if(sdl_init() < 0) {
        return -1;
    }

    // Initialize LVGL
    lvgl_init();

    // Start tick thread
    pthread_t tick_thread_handle;
    pthread_create(&tick_thread_handle, NULL, tick_thread, NULL);

    // Initialize UI
    ui_init();

    printf("Simulator initialized. Use mouse to interact with the UI.\n");
    printf("Press ESC or close window to exit.\n");

    // Main loop
    SDL_Event e;
    int quit = 0;
    
    while(!quit) {
        // Handle SDL events
        while(SDL_PollEvent(&e)) {
            if(e.type == SDL_QUIT) {
                quit = 1;
            } else if(e.type == SDL_KEYDOWN) {
                if(e.key.keysym.sym == SDLK_ESCAPE) {
                    quit = 1;
                }
            }
        }

        // Simulate sensor readings and thermostat logic
        simulate_sensors();
        
        // Update top bar (datetime and Bluetooth status)
        update_top_bar();

        // Handle LVGL tasks
        lv_timer_handler();

        // Small delay to prevent 100% CPU usage
        usleep(5000);
    }

    // Cleanup
    tick_thread_active = 0;
    pthread_join(tick_thread_handle, NULL);

    free(buf1_1);
    free(tft_fb);
    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    printf("Simulator closed.\n");
    return 0;
}
