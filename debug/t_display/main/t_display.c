/* Display demos use the shared controller; no board wiring or panel setup. */
#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_err.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_psram.h"
#include "display_control.h"
#include "display_lvgl.h"

static const char *TAG = "t_display";
#if CONFIG_T_DISPLAY_DEMO_COLORS
static const display_control_info_t *s_info;

static void delay_ms(unsigned ms)
{
    vTaskDelay(pdMS_TO_TICKS(ms));
}
#endif

#if CONFIG_T_DISPLAY_DEMO_COLORS
static void pixel_set(uint8_t *fb, int x, int y, uint32_t rgb)
{
    uint8_t *p = fb + ((size_t)y * s_info->h_res + x) * 3;
    p[0] = rgb;
    p[1] = rgb >> 8;
    p[2] = rgb >> 16;
}

static void paint(uint8_t *fb, int pattern)
{
    static const uint32_t colors[] = {
        0xFF0000, 0x00FF00, 0x0000FF, 0xFFFFFF, 0x000000,
        0xFFFF00, 0x00FFFF, 0xFF00FF,
    };
    for (int y = 0; y < s_info->v_res; ++y) {
        for (int x = 0; x < s_info->h_res; ++x) {
            uint32_t rgb;
            if (pattern < 5) {
                rgb = colors[pattern];
            } else if (pattern == 5) {
                // Bands span the full width, so they survive unknown cropping.
                rgb = colors[y * 8 / s_info->v_res];
            } else if (pattern == 6) {
                unsigned gray = (unsigned)y * 255 / (s_info->v_res - 1);
                rgb = gray * 0x010101;
            } else {
                rgb = ((x / 20 + y / 20) & 1) ? 0x303030 : 0xC0C0C0;
                if (x % 100 < 2) rgb = 0xFF0000;
                if (y % 100 < 2) rgb = 0x00FF00;
                if (x < 2 || x >= s_info->h_res - 2 ||
                    y < 2 || y >= s_info->v_res - 2) rgb = 0xFFFFFF;
            }
            pixel_set(fb, x, y, rgb);
        }
        if (y % 128 == 0) taskYIELD();
    }
}

static void present(uint8_t *fb, int pattern)
{
    paint(fb, pattern);
    /* Supplying the driver's own frame buffer performs the required cache
     * writeback. The driver continuously scans it out over DSI. */
    ESP_ERROR_CHECK(display_control_draw_bitmap(0, 0, s_info->h_res, s_info->v_res, fb));
}
#endif

void app_main(void)
{
    ESP_ERROR_CHECK(display_control_init());
    ESP_LOGI(TAG, "Shared display controller initialized, PSRAM: %u bytes",
             (unsigned)esp_psram_get_size());
#if CONFIG_T_DISPLAY_DEMO_LVGL
    display_lvgl_start();
#else
    s_info = display_control_get_info();
    void *frame_buffer;
    ESP_ERROR_CHECK(display_control_get_frame_buffer(&frame_buffer));
    uint8_t *fb = frame_buffer;
    static const char *names[] = {
        "RED", "GREEN", "BLUE", "WHITE", "BLACK",
        "COLOR BARS", "GRAYSCALE", "GRID (20 px; red/green lines every 100 px)",
    };
    unsigned cycle = 0;
    while (1) {
        for (unsigned i = 0; i < sizeof(names) / sizeof(names[0]); ++i) {
            ESP_LOGI(TAG, "Cycle %u: %s", cycle, names[i]);
            present(fb, i);
            delay_ms(CONFIG_T_DISPLAY_HOLD_MS);
        }
        present(fb, 3);
        // Test PWM between 0 and the configured limit; do not exceed that limit.
        for (unsigned i = 0; i <= 4; ++i) {
            unsigned percent = CONFIG_DISPLAY_HD69001_BACKLIGHT_PERCENT * i / 4;
            ESP_LOGI(TAG, "Backlight: %u%%", percent);
            ESP_ERROR_CHECK(display_control_set_brightness(percent));
            delay_ms(500);
        }
        ESP_LOGI(TAG, "Free PSRAM: %u bytes",
                 (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
        ++cycle;
    }
#endif
}
