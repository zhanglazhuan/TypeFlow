#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_psram.h"
#include "esp_timer.h"
#include "display_control.h"
#include "app_event.h"
#include "ls_theme.h"
#include "uilv_assets.h"
#include "uilv.h"

typedef struct {
    void (*callback)(void *data);
    void *data;
} ui_call_t;

static const char *TAG = "uilv";
static lv_display_t *s_display;
static void *s_draw_buffer;
static uint8_t *s_rotate_buffer;
static size_t s_buffer_bytes;
static QueueHandle_t s_calls;
static TaskHandle_t s_owner;
static lv_font_t s_cjk_with_fallback;
const lv_font_t *g_cjk_font;

_Static_assert(LV_DRAW_BUF_STRIDE_ALIGN == 1, "uilv requires tightly packed pixel rows");

static uint32_t tick_ms(void)
{
    return (uint32_t)(esp_timer_get_time() / 1000);
}

static bool spi_transfer_done(esp_lcd_panel_io_handle_t io,
                               esp_lcd_panel_io_event_data_t *event, void *ctx)
{
    (void)io;
    (void)event;
    lv_display_flush_ready(ctx);
    return false;
}

static void flush(lv_display_t *display, const lv_area_t *area, uint8_t *pixels)
{
    const display_control_info_t *info = display_control_get_info();
    lv_area_t native = *area;
    uint8_t *native_pixels = pixels;
    lv_display_rotation_t rotation = lv_display_get_rotation(display);
    if (rotation != LV_DISPLAY_ROTATION_0) {
        int32_t width = lv_area_get_width(area), height = lv_area_get_height(area);
        unsigned bytes_per_pixel = info->bits_per_pixel / 8;
        if (!s_rotate_buffer || (size_t)width * height * bytes_per_pixel > s_buffer_bytes) {
            ESP_LOGE(TAG, "Partial buffer exceeds rotation scratch space");
            lv_display_flush_ready(display);
            return;
        }
        lv_display_rotate_area(display, &native);
        lv_draw_sw_rotate(pixels, s_rotate_buffer, width, height, width * bytes_per_pixel,
                          lv_area_get_width(&native) * bytes_per_pixel,
                          rotation, lv_display_get_color_format(display));
        native_pixels = s_rotate_buffer;
    }
    if (info->bits_per_pixel == 16) {
        lv_draw_sw_rgb565_swap(native_pixels, lv_area_get_size(&native));
    }
    esp_err_t err = display_control_draw_bitmap(native.x1 + info->visible_x_offset, native.y1,
        native.x2 + info->visible_x_offset + 1, native.y2 + 1, native_pixels);
    if (err != ESP_OK) ESP_LOGE(TAG, "flush failed: %s", esp_err_to_name(err));
    if (info->draw_is_synchronous || err != ESP_OK) lv_display_flush_ready(display);
}

bool uilv_is_owner_task(void)
{
    return s_owner && s_owner == xTaskGetCurrentTaskHandle();
}

void uilv_set_cjk_font(const lv_font_t *font)
{
    if (!uilv_is_owner_task()) return;
    if (!font || font == &lv_font_montserrat_14) {
        g_cjk_font = &lv_font_montserrat_14;
    } else {
        s_cjk_with_fallback = *font;
        s_cjk_with_fallback.fallback = &lv_font_montserrat_14;
        g_cjk_font = &s_cjk_with_fallback;
    }
}

esp_err_t uilv_init(void)
{
    if (s_display) return uilv_is_owner_task() ? ESP_OK : ESP_ERR_INVALID_STATE;
    if (!display_control_get_panel() || lv_is_initialized()) return ESP_ERR_INVALID_STATE;
    const display_control_info_t *info = display_control_get_info();
    if (info->bits_per_pixel != 16 && info->bits_per_pixel != 24) return ESP_ERR_NOT_SUPPORTED;
    esp_err_t err = app_event_init();
    if (err != ESP_OK) return err;

    lv_init();
    lv_tick_set_cb(tick_ms);
    s_display = lv_display_create(info->visible_h_res ? info->visible_h_res : info->h_res, info->v_res);
    if (!s_display) { err = ESP_ERR_NO_MEM; goto fail; }
#if CONFIG_UILV_ROTATION_90
    lv_display_set_rotation(s_display, LV_DISPLAY_ROTATION_90);
#elif CONFIG_UILV_ROTATION_180
    lv_display_set_rotation(s_display, LV_DISPLAY_ROTATION_180);
#elif CONFIG_UILV_ROTATION_270
    lv_display_set_rotation(s_display, LV_DISPLAY_ROTATION_270);
#endif
    const lv_color_format_t format = info->bits_per_pixel == 24
        ? LV_COLOR_FORMAT_RGB888 : LV_COLOR_FORMAT_RGB565;
    lv_display_set_color_format(s_display, format);
    s_buffer_bytes = (size_t)lv_display_get_horizontal_resolution(s_display) *
                     CONFIG_UILV_DRAW_BUF_LINES * info->bits_per_pixel / 8;
    uint32_t caps = MALLOC_CAP_8BIT | MALLOC_CAP_INTERNAL;
#if CONFIG_SPIRAM
    if (esp_psram_is_initialized()) caps = MALLOC_CAP_8BIT | MALLOC_CAP_SPIRAM;
#endif
    s_draw_buffer = heap_caps_malloc(s_buffer_bytes, caps);
    if (lv_display_get_rotation(s_display) != LV_DISPLAY_ROTATION_0)
        s_rotate_buffer = heap_caps_malloc(s_buffer_bytes, caps);
    s_calls = xQueueCreate(16, sizeof(ui_call_t));
    if (!s_draw_buffer || !s_calls ||
        (lv_display_get_rotation(s_display) != LV_DISPLAY_ROTATION_0 && !s_rotate_buffer)) {
        err = ESP_ERR_NO_MEM; goto fail;
    }
    lv_display_set_buffers(s_display, s_draw_buffer, NULL, s_buffer_bytes, LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(s_display, flush);
    if (!info->draw_is_synchronous) {
        const esp_lcd_panel_io_callbacks_t callbacks = { .on_color_trans_done = spi_transfer_done };
        err = esp_lcd_panel_io_register_event_callbacks(display_control_get_io(), &callbacks, s_display);
        if (err != ESP_OK) goto fail;
    }
    s_owner = xTaskGetCurrentTaskHandle();
#if CONFIG_UILV_CJK_FONT_HARMONY
    uilv_set_cjk_font(&font_harmony);
#elif CONFIG_UILV_CJK_FONT_DENG
    uilv_set_cjk_font(&font_deng);
#else
    uilv_set_cjk_font(NULL);
#endif
    ls_theme_init(s_display);
    ESP_LOGI(TAG, "LVGL %d.%d.%d ready: %dx%d, RGB%d, draw buffer %u bytes",
             LVGL_VERSION_MAJOR, LVGL_VERSION_MINOR, LVGL_VERSION_PATCH,
             (int)lv_display_get_horizontal_resolution(s_display),
             (int)lv_display_get_vertical_resolution(s_display), info->bits_per_pixel, (unsigned)s_buffer_bytes);
    return ESP_OK;
fail:
    if (s_display) lv_display_delete(s_display);
    s_display = NULL;
    free(s_draw_buffer);
    s_draw_buffer = NULL;
    free(s_rotate_buffer);
    s_rotate_buffer = NULL;
    if (s_calls) vQueueDelete(s_calls);
    s_calls = NULL;
    lv_deinit();
    return err;
}

lv_display_t *uilv_get_display(void)
{
    return s_display;
}

esp_err_t uilv_call_async(void (*callback)(void *data), void *data)
{
    if (!callback) return ESP_ERR_INVALID_ARG;
    if (!s_calls) return ESP_ERR_INVALID_STATE;
    const ui_call_t call = { .callback = callback, .data = data };
    return xQueueSend(s_calls, &call, 0) == pdTRUE ? ESP_OK : ESP_ERR_TIMEOUT;
}

uint32_t uilv_process(void)
{
    if (!uilv_is_owner_task()) return 20;
    ui_call_t call;
    for (unsigned i = 0; i < 16 && xQueueReceive(s_calls, &call, 0) == pdTRUE; ++i) {
        call.callback(call.data);
    }
    return lv_timer_handler();
}
