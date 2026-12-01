#include "ui_port.h"
#include "display_control.h"
#include "app_event.h"
#include "hal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

unsigned test_ticks, test_flushes, test_saves, test_brightness = 50;
bool test_brightness_fail, test_save_fail;
struct ui_test_queue { unsigned length, size, head, count; uint8_t *items; };
static uint8_t s_native[600 * 1424 * 3];
static const display_control_info_t s_info = {
    .h_res = 600, .v_res = 1424, .visible_h_res = 280, .visible_x_offset = 160,
    .bits_per_pixel = 24, .draw_is_synchronous = true,
};
esp_event_base_t APP_EVENT = "APP_EVENT";
esp_err_t app_event_init(void) { return ESP_OK; }
TaskHandle_t xTaskGetCurrentTaskHandle(void) { return (TaskHandle_t)(uintptr_t)1; }
QueueHandle_t xQueueCreate(unsigned length, unsigned size)
{
    QueueHandle_t q = calloc(1, sizeof(*q));
    assert(q); q->items = malloc(length * size); assert(q->items);
    q->length = length; q->size = size; return q;
}
int xQueueSend(QueueHandle_t q, const void *item, unsigned ticks)
{
    (void)ticks;
    if (q->count == q->length) return 0;
    memcpy(q->items + ((q->head + q->count) % q->length) * q->size, item, q->size);
    ++q->count; return pdTRUE;
}
int xQueueReceive(QueueHandle_t q, void *item, unsigned ticks)
{
    (void)ticks;
    if (!q->count) return 0;
    memcpy(item, q->items + q->head * q->size, q->size);
    q->head = (q->head + 1) % q->length; --q->count; return pdTRUE;
}
void vQueueDelete(QueueHandle_t q) { free(q->items); free(q); }
void *heap_caps_malloc(size_t size, unsigned caps) { (void)caps; return malloc(size); }
int64_t esp_timer_get_time(void) { return (int64_t)test_ticks * 1000; }
esp_err_t esp_lcd_panel_io_register_event_callbacks(esp_lcd_panel_io_handle_t io,
    const esp_lcd_panel_io_callbacks_t *cb, void *ctx) { (void)io; (void)cb; (void)ctx; return ESP_OK; }
esp_lcd_panel_handle_t display_control_get_panel(void) { return (void *)(uintptr_t)1; }
esp_lcd_panel_io_handle_t display_control_get_io(void) { return NULL; }
const display_control_info_t *display_control_get_info(void) { return &s_info; }
esp_err_t display_control_draw_bitmap(int x1, int y1, int x2, int y2, const void *pixels)
{
    assert(x1 >= 160 && x2 <= 440 && y1 >= 0 && y2 <= 1424);
    assert(x2 > x1 && y2 > y1);
    for (int y = y1; y < y2; ++y)
        memcpy(s_native + (y * 600 + x1) * 3,
               (const uint8_t *)pixels + (y - y1) * (x2 - x1) * 3, (x2 - x1) * 3);
    ++test_flushes;
    return ESP_OK;
}
const esp_app_desc_t *esp_app_get_description(void)
{
    static const esp_app_desc_t info = { .version = "0.1.0", .project_name = "TypeFlow" };
    return &info;
}
void settings_hal_read_info(settings_hal_info_t *info)
{
    memset(info, 0, sizeof(*info));
    strcpy(info->version, "0.1.0"); strcpy(info->project, "TypeFlow");
    info->flash_bytes = 16 * 1024 * 1024; info->dict_bytes = 6 * 1024 * 1024;
    info->user_bytes = 1024 * 1024; info->heap_free = 240 * 1024;
    info->psram_free = 28 * 1024 * 1024; info->ota_supported = true;
}
uint8_t settings_hal_get_brightness(void) { return test_brightness; }
esp_err_t settings_hal_preview_brightness(uint8_t percent)
{
    if (test_brightness_fail) return ESP_FAIL;
    test_brightness = percent; return ESP_OK;
}
esp_err_t settings_hal_save_brightness(uint8_t percent)
{
    (void)percent; ++test_saves; return test_save_fail ? ESP_FAIL : ESP_OK;
}
void test_dump_frame(const char *path)
{
    FILE *file = fopen(path, "wb"); assert(file);
    for (int y = 0; y < 280; ++y)
        for (int x = 0; x < 1424; ++x)
            assert(fwrite(s_native + (x * 600 + (279 - y + 160)) * 3, 1, 3, file) == 3);
    fclose(file);
}
uint32_t test_pixel(int x, int y)
{
    const uint8_t *p = s_native + (x*600+(279-y+160))*3;
    return ((uint32_t)p[2]<<16) | ((uint32_t)p[1]<<8) | p[0];
}
