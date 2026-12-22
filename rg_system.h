#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdio.h>
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#ifdef __cplusplus
extern "C" {
#endif

// Small compatibility layer for the cabinet game loops.
enum {
    RG_KEY_MENU=1, RG_KEY_DOWN=2, RG_KEY_UP=8, RG_KEY_LEFT=16, RG_KEY_RIGHT=32,
    RG_KEY_START=64, RG_KEY_B=128, RG_KEY_A=256, RG_KEY_L=512, RG_KEY_R=1024,
    RG_KEY_SELECT=4096, RG_PIXEL_565_LE=0, MEM_SLOW=0, RG_TASK_PRIORITY_4=6
};
#define RG_CARD_ROOT "/card"
#define RG_CARD_ROMS RG_CARD_ROOT "/roms"
#define RG_BASE_PATH_SAVES RG_CARD_ROOT "/profiles"
#define RG_LOGI printf
#define RG_PANIC(x) do { rg_gui_alert("Game error",x); esp_restart(); } while(0)
typedef struct { int16_t left, right; } rg_audio_frame_t;
typedef struct { int width,height,stride,format; void *data; } rg_surface_t;
typedef struct { size_t size; } file_info_t;
file_info_t rg_storage_stat(const char *path);
void *rg_alloc(size_t n,int type);
void rg_gui_alert(const char *name,const char *message);
uint16_t cabinetKeys(void);
#define rg_input_read_gamepad() (cabinetKeys() & 2047u)
#define rg_task_delay(ms) vTaskDelay(pdMS_TO_TICKS(ms))
#define rg_system_timer esp_timer_get_time
#define rg_system_exit esp_restart
#define rg_system_tick(t) ((void)0)
#define rg_system_set_tick_rate(hz) ((void)0)
TaskHandle_t rg_task_create(const char*,TaskFunction_t,void*,int,int,int);
void rg_audio_submit(rg_audio_frame_t*,int);
rg_surface_t *rg_surface_create(int,int,int,int);
void rg_display_submit(rg_surface_t*,int);
static inline bool rg_display_sync(bool wait){return true;} // submit waits for DMA
void rg_gui_set_surface(rg_surface_t*);
void rg_gui_draw_rect(int,int,int,int,int,int,int);
void rg_gui_draw_text(int,int,int,const char*,int,int,int);
enum { RG_TEXT_ALIGN_CENTER, RG_FILE_USER_BUFFER, RG_DIALOG_FLAG_NORMAL, RG_DIALOG_CANCELLED=-1 };
typedef struct { int value; const char *label; void *extra; int flags; void *cb; } rg_gui_option_t;
#define RG_DIALOG_END {0,NULL,NULL,0,NULL}
int rg_gui_dialog(const char*,const rg_gui_option_t*,int);
void rg_storage_mkdir(const char*);
bool rg_storage_read_file(const char*,void**,size_t*,int);
bool rg_storage_write_file(const char*,const void*,size_t,int);
#ifdef __cplusplus
}
#endif
