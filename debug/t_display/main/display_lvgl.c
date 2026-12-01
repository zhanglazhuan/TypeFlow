#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_err.h"
#include "esp_log.h"
#include "lvgl.h"
#include "uilv.h"
#include "display_control.h"
#include "display_lvgl.h"

static const char *TAG = "display_lvgl";
static const display_control_info_t *s_info;

static lv_obj_t *label_create(lv_obj_t *parent, const char *text,
                              const lv_font_t *font, uint32_t color)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(color), 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    return label;
}

static void hello_world_create(lv_display_t *display)
{
    lv_obj_t *screen = lv_display_get_screen_active(display);
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x101820), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *title = label_create(screen, "Hello World", &lv_font_montserrat_28, 0xFFFFFF);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -38);
    lv_obj_t *subtitle = label_create(screen, "LVGL 9.5.0  /  ESP32-P4", &lv_font_montserrat_20, 0x39C9DB);
    lv_obj_align(subtitle, LV_ALIGN_CENTER, 0, 18);
    lv_obj_t *size = label_create(screen, "", LV_FONT_DEFAULT, 0xA0ADBA);
    lv_label_set_text_fmt(size, "%ld x %ld", (long)lv_display_get_horizontal_resolution(display),
                          (long)lv_display_get_vertical_resolution(display));
    lv_obj_align(size, LV_ALIGN_CENTER, 0, 58);
    lv_obj_t *left = label_create(screen, "L", &lv_font_montserrat_28, 0xFFFFFF);
    lv_obj_align(left, LV_ALIGN_LEFT_MID, 8, 0);
    lv_obj_t *right = label_create(screen, "R", &lv_font_montserrat_28, 0xFFFFFF);
    lv_obj_align(right, LV_ALIGN_RIGHT_MID, -8, 0);
}

static void lvgl_task(void *arg)
{
    (void)arg;
    s_info = display_control_get_info();
    ESP_ERROR_CHECK(s_info->bits_per_pixel == 24 && s_info->draw_is_synchronous
                    ? ESP_OK : ESP_ERR_NOT_SUPPORTED);
    ESP_ERROR_CHECK(uilv_init());
    lv_display_t *display = uilv_get_display();
    hello_world_create(display);
    lv_refr_now(display);
    ESP_LOGI(TAG, "Landscape Hello World rendered with LVGL rotation");

    /* All UI and timer handling stays in this task; no LVGL mutex needed. */
    while (1) {
        uint32_t wait_ms = uilv_process();
        if (wait_ms > 20) wait_ms = 20;
        if (wait_ms < 5) wait_ms = 5;
        vTaskDelay(pdMS_TO_TICKS(wait_ms));
    }
}

void display_lvgl_start(void)
{
    BaseType_t result = xTaskCreate(lvgl_task, "display_lvgl", 8192, NULL, 2, NULL);
    ESP_ERROR_CHECK(result == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);
}
