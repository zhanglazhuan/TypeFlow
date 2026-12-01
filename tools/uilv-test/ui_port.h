#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include "esp_err.h"
#define CONFIG_UILV_DRAW_BUF_LINES 64
#define CONFIG_UILV_ROTATION_270 1
#define CONFIG_UILV_CJK_FONT_DENG 1
#define CONFIG_SPIRAM 0
#define MALLOC_CAP_8BIT 1
#define MALLOC_CAP_INTERNAL 2
#define MALLOC_CAP_SPIRAM 4
#define pdTRUE 1
typedef void *TaskHandle_t;
typedef struct ui_test_queue *QueueHandle_t;
TaskHandle_t xTaskGetCurrentTaskHandle(void);
QueueHandle_t xQueueCreate(unsigned length, unsigned item_size);
int xQueueSend(QueueHandle_t queue, const void *item, unsigned ticks);
int xQueueReceive(QueueHandle_t queue, void *item, unsigned ticks);
void vQueueDelete(QueueHandle_t queue);
void *heap_caps_malloc(size_t size, unsigned caps);
int64_t esp_timer_get_time(void);
typedef void *esp_lcd_panel_handle_t;
typedef void *esp_lcd_panel_io_handle_t;
typedef struct { int unused; } esp_lcd_panel_io_event_data_t;
typedef struct {
    bool (*on_color_trans_done)(esp_lcd_panel_io_handle_t, esp_lcd_panel_io_event_data_t *, void *);
} esp_lcd_panel_io_callbacks_t;
esp_err_t esp_lcd_panel_io_register_event_callbacks(esp_lcd_panel_io_handle_t,
    const esp_lcd_panel_io_callbacks_t *, void *);
typedef struct { char version[32], project_name[32]; } esp_app_desc_t;
const esp_app_desc_t *esp_app_get_description(void);
extern unsigned test_ticks, test_flushes, test_saves, test_brightness;
extern bool test_brightness_fail, test_save_fail;
void test_dump_frame(const char *path);
uint32_t test_pixel(int x, int y);
