/* Native widget tests: real LVGL and migrated UI; ESP events/dispatch are fakes.
 * The ESP display port, FreeRTOS ownership and electrical timing are not simulated.
 */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "uilv.h"
#include "uilv_assets.h"
#include "app_event.h"
#include "page_navigator.h"
#include "lv_page.h"
#include "lv_toast.h"
#include "lv_bottom_sheet.h"
#include "lv_num_input.h"
#include "lv_home_indicator.h"
#include "lv_knob_indicator.h"
#include "pinyin_zh_cn.h"

esp_event_base_t APP_EVENT = "APP_EVENT";
const lv_font_t *g_cjk_font;
/* UI tests isolate storage; structured log behavior is tested in system-test. */
void log_page_nav(const char *direction, const char *page) { (void)direction; (void)page; }
static esp_event_handler_t s_handler;
static void *s_handler_arg;
static struct { void (*callback)(void *); void *data; } s_calls[16];
static unsigned s_call_count;
static unsigned s_flush_count;

esp_err_t app_event_init(void) { return ESP_OK; }
esp_err_t esp_event_handler_register(esp_event_base_t base, int32_t id,
                                     esp_event_handler_t handler, void *arg)
{
    assert(base == APP_EVENT && id == ESP_EVENT_ANY_ID);
    s_handler = handler;
    s_handler_arg = arg;
    return ESP_OK;
}
esp_err_t uilv_call_async(void (*callback)(void *), void *data)
{
    if (s_call_count == 16) return ESP_ERR_TIMEOUT;
    s_calls[s_call_count].callback = callback;
    s_calls[s_call_count++].data = data;
    return ESP_OK;
}
static void drain(void)
{
    for (unsigned i = 0; i < s_call_count; ++i) s_calls[i].callback(s_calls[i].data);
    s_call_count = 0;
    lv_tick_inc(50);
    lv_timer_handler();
}
static void flush(lv_display_t *display, const lv_area_t *area, uint8_t *pixels)
{
    (void)area;
    (void)pixels;
    ++s_flush_count;
    lv_display_flush_ready(display);
}
static lv_obj_t *build_page(app_handle_t app, void *data)
{
    (void)app;
    return lv_page_create(data ? "Second" : "First", false, NULL, NULL).screen;
}

int main(void)
{
    lv_init();
    g_cjk_font = &lv_font_montserrat_14;
    lv_display_t *display = lv_display_create(600, 1424);
    assert(display);
    lv_display_set_color_format(display, LV_COLOR_FORMAT_RGB888);
    static uint8_t pixels[600 * 64 * 3];
    lv_display_set_buffers(display, pixels, NULL, sizeof(pixels), LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(display, flush);

    lv_font_glyph_dsc_t glyph;
    assert(lv_font_get_glyph_dsc(&font_harmony, &glyph, 0x4F60, 0));
    assert(lv_font_get_glyph_dsc(&font_deng, &glyph, 0x4F60, 0));
    assert(ic_wifi.header.w == 24 && ic_settings_60x60.header.w == 60);
    unsigned words = 0;
    while (g_pinyin_zh_cn_dict[words].py) ++words;
    assert(words >= 300 && strcmp(g_pinyin_zh_cn_dict[0].py, "a") == 0);

    page_navigator_t nav;
    page_navigator_page_t registry[2];
    page_navigator_init(&nav, registry, 2, NULL);
    assert(page_navigator_register_page(&nav, 1, build_page) == 0);
    assert(page_navigator_register_page(&nav, 2, build_page) == 0);
    assert(page_navigator_register_page(&nav, 3, build_page) == -1);
    page_navigator_navigate_to(&nav, NULL, 1, NULL);
    page_navigator_push(&nav, 1);
    page_navigator_navigate_to(&nav, NULL, 2, &nav);
    assert(page_navigator_navigate_pop(&nav, NULL));
    assert(!page_navigator_navigate_pop(&nav, NULL));
    for (int i = 1; i <= 15; ++i) page_navigator_push(&nav, i);
    assert(nav.stack_top == 9 && nav.stack[0] == 6 && nav.stack[9] == 15);
    drain();

    lv_status_bar_t *sb = lv_status_bar_get();
    assert(sb && s_handler);
    app_event_clock_tick_t time = { .hour = 12, .minute = 34, .synced = true };
    s_handler(s_handler_arg, APP_EVENT, APP_EVT_CLOCK_TICK, &time);
    assert(strcmp(lv_label_get_text(sb->time_label), "--:--") == 0);
    time.hour = 0; // Event data lifetime ended: the queued callback must use its copy.
    drain();
    assert(strcmp(lv_label_get_text(sb->time_label), "12:34") == 0);
    app_event_wifi_t wifi = { .connected = true };
    s_handler(s_handler_arg, APP_EVENT, APP_EVT_WIFI_CHANGED, &wifi);
    drain();
    assert(!lv_obj_has_flag(sb->wifi_icon, LV_OBJ_FLAG_HIDDEN));
    app_event_battery_t battery = { .percent = 25, .charging = true };
    s_handler(s_handler_arg, APP_EVENT, APP_EVT_BATTERY_CHANGED, &battery);
    drain();
    assert(lv_image_get_src(sb->battery_icon) == &ic_battery_android_bolt);

    lv_obj_t *screen = lv_screen_active();
    lv_obj_t *number = lv_number_input_create(screen, NULL, 10, 2, NULL);
    lv_num_input_set_height(number, 48);
    lv_obj_t *input = lv_obj_get_child(number, 0);
    lv_obj_t *textarea = lv_obj_get_child(input, 1);
    lv_obj_send_event(lv_obj_get_child(input, 2), LV_EVENT_CLICKED, NULL);
    assert(strcmp(lv_textarea_get_text(textarea), "12") == 0);
    lv_obj_send_event(lv_obj_get_child(input, 0), LV_EVENT_CLICKED, NULL);
    assert(strcmp(lv_textarea_get_text(textarea), "10") == 0);
    assert(lv_home_indicator_create(screen) && lv_knob_indicator_create(screen));
    lv_bottom_sheet_t *sheet = lv_bottom_sheet_create(screen);
    assert(sheet && lv_bottom_sheet_get_content(sheet));
    assert(lv_bottom_sheet_add_header(sheet, "Settings"));
    lv_bottom_sheet_set_height(sheet, 200);
    lv_bottom_sheet_close(sheet);
    drain();
    uint32_t top_children = lv_obj_get_child_count(lv_layer_top());
    lv_toast_show("Hello", 100);
    assert(lv_obj_get_child_count(lv_layer_top()) == top_children + 1);
    lv_tick_inc(150);
    lv_timer_handler();
    assert(lv_obj_get_child_count(lv_layer_top()) == top_children);
    assert(s_flush_count > 0);
    page_navigator_deinit(&nav);
    lv_deinit();
    puts("PASS: fonts, images, dictionary, navigation, deferred status events, numeric input, sheets and toast");
    return 0;
}
