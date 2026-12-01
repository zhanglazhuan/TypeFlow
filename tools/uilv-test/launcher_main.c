#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "ui_port.h"
#include "uilv.h"
#include "app_manager.h"
#include "launcher.h"
#include "settings_app.h"

static unsigned s_starts, s_stops;
static void pump(void) { test_ticks += 50; uilv_process(); lv_refr_now(uilv_get_display()); }
static lv_obj_t *find_text(lv_obj_t *root, const char *text)
{
    if (lv_obj_check_type(root, &lv_label_class) && !strcmp(lv_label_get_text(root), text)) return root;
    for (uint32_t i = 0; i < lv_obj_get_child_count(root); ++i) {
        lv_obj_t *found = find_text(lv_obj_get_child(root, i), text);
        if (found) return found;
    }
    return NULL;
}
static lv_obj_t *find_slider(lv_obj_t *root)
{
    if (lv_obj_check_type(root, &lv_slider_class)) return root;
    for (uint32_t i = 0; i < lv_obj_get_child_count(root); ++i) {
        lv_obj_t *found = find_slider(lv_obj_get_child(root, i));
        if (found) return found;
    }
    return NULL;
}
static void check_bounds(lv_obj_t *root)
{
    lv_obj_update_layout(root);
    for (uint32_t i = 0; i < lv_obj_get_child_count(root); ++i) {
        lv_obj_t *child = lv_obj_get_child(root, i);
        lv_area_t area; lv_obj_get_coords(child, &area);
        assert(area.x1 >= 0 && area.x2 < 1424 && area.y1 >= 0 && area.y2 < 280);
    }
}
static void dummy_start(lv_obj_t *root, lv_group_t *group) { (void)root; (void)group; ++s_starts; }
static void dummy_stop(void) { ++s_stops; }

int main(void)
{
    assert(uilv_init() == ESP_OK);
    lv_display_t *display = uilv_get_display();
    assert(lv_display_get_rotation(display) == LV_DISPLAY_ROTATION_270);
    assert(lv_display_get_horizontal_resolution(display) == 1424);
    assert(lv_display_get_vertical_resolution(display) == 280);
    /* Rotation coordinates cover the four glass corners, including non-origin tiles. */
    const int corners[4][4] = {{0,0,279,0},{1423,0,279,1423},{0,279,0,0},{1423,279,0,1423}};
    for (int i = 0; i < 4; ++i) {
        lv_area_t area = { corners[i][0], corners[i][1], corners[i][0], corners[i][1] };
        lv_display_rotate_area(display, &area);
        assert(area.x1 == corners[i][2] && area.y1 == corners[i][3]);
    }
    uint8_t source[7*3*3], rotated[sizeof(source)];
    for (unsigned i = 0; i < sizeof(source); ++i) source[i] = (uint8_t)i;
    lv_draw_sw_rotate(source, rotated, 7, 3, 7*3, 3*3, LV_DISPLAY_ROTATION_270, LV_COLOR_FORMAT_RGB888);
    for (int y = 0; y < 3; ++y) for (int x = 0; x < 7; ++x)
        assert(!memcmp(source+(y*7+x)*3, rotated+(x*3+(2-y))*3, 3));
    const uint32_t colors[] = { 0xff0000, 0x00ff00, 0x0000ff, 0xffffff };
    lv_obj_t *initial = lv_screen_active();
    lv_obj_remove_flag(initial, LV_OBJ_FLAG_SCROLLABLE);
    for (int i = 0; i < 4; ++i) {
        lv_obj_t *pixel = lv_obj_create(initial);
        lv_obj_remove_style_all(pixel);
        lv_obj_set_size(pixel, 1, 1);
        lv_obj_set_pos(pixel, corners[i][0], corners[i][1]);
        lv_obj_set_style_bg_color(pixel, lv_color_hex(colors[i]), 0);
        lv_obj_set_style_bg_opa(pixel, LV_OPA_COVER, 0);
    }
    pump();
    for (int i = 0; i < 4; ++i)
        assert(test_pixel(corners[i][0], corners[i][1]) == colors[i]);

    assert(app_manager_init() == ESP_OK && settings_app_register() == ESP_OK);
    assert(settings_app_register() == ESP_ERR_INVALID_STATE);
    assert(app_manager_get_num_apps() == 1);
    assert(launcher_init() == ESP_OK);
    lv_obj_t *home = launcher_get_home_screen();
    pump(); check_bounds(home);
    assert(find_text(home, "设置") && find_text(home, "1 个应用"));
    test_dump_frame("launcher.bgr");
    assert(launcher_open_app("missing") == ESP_ERR_NOT_FOUND);
    assert(lv_screen_active() == home && !app_manager_is_app_running());
    /* The actual launcher card is focused and launched by the keyboard API. */
    input_event_t enter = { .key = INPUT_KEY_ENTER, .pressed = false };
    assert(launcher_handle_input(&enter) && !app_manager_is_app_running());
    enter.pressed = true;
    assert(launcher_handle_input(&enter));
    assert(app_manager_is_app_running());
    assert(launcher_open_app("Settings") == ESP_ERR_INVALID_STATE);
    pump();
    assert(!strcmp(app_manager_get_current_app_name(), "Settings"));
    lv_obj_t *settings = lv_screen_active();
    assert(settings != home);
    check_bounds(settings);
    test_dump_frame("settings-display.bgr");
    lv_obj_t *slider = find_slider(settings); assert(slider);
    lv_slider_set_value(slider, 73, LV_ANIM_OFF);
    lv_obj_send_event(slider, LV_EVENT_VALUE_CHANGED, NULL);
    assert(test_brightness == 73 && test_saves == 0);
    lv_obj_send_event(slider, LV_EVENT_RELEASED, NULL);
    assert(test_saves == 1 && find_text(settings, "已保存"));
    test_save_fail = true;
    lv_obj_send_event(slider, LV_EVENT_RELEASED, NULL);
    assert(find_text(settings, "保存失败，请重试"));
    test_save_fail = false;
    test_brightness_fail = true;
    lv_slider_set_value(slider, 80, LV_ANIM_OFF);
    lv_obj_send_event(slider, LV_EVENT_VALUE_CHANGED, NULL);
    assert(test_brightness == 73 && find_text(settings, "亮度调整失败"));
    assert(lv_slider_get_value(slider) == 73);
    test_brightness_fail = false;
    lv_obj_t *storage = find_text(settings, "存储"); assert(storage);
    lv_obj_send_event(lv_obj_get_parent(storage), LV_EVENT_CLICKED, NULL);
    pump();
    assert(find_text(settings, "6.0 MiB") && find_text(settings, "1.0 MiB"));
    test_dump_frame("settings-storage.bgr");
    launcher_send_key(LV_KEY_ESC); pump();
    assert(app_manager_is_app_running() && find_slider(lv_screen_active()));
    launcher_send_key(LV_KEY_ESC); pump();
    assert(!app_manager_is_app_running() && lv_screen_active() == home);
    lv_mem_monitor_t memory_before, memory_after;
    lv_mem_monitor(&memory_before);
    for (int i = 0; i < 20; ++i) {
        assert(launcher_open_app("Settings") == ESP_OK); pump();
        launcher_return_home(); pump();
        assert(lv_screen_active() == home);
    }
    lv_mem_monitor(&memory_after);
    assert(memory_after.free_size + 512 >= memory_before.free_size);
    application_t hidden = { .name="Hidden", .start_func=dummy_start, .stop_func=dummy_stop, .hidden=true };
    assert(app_manager_add_application(&hidden) == ESP_OK);
    launcher_home_ui(); pump(); assert(find_text(home, "1 个应用"));
    assert(launcher_open_app("Hidden") == ESP_OK);
    launcher_return_home(); pump(); /* Cancel before delayed start; no stale timer/callback. */
    assert(s_starts == 0 && s_stops == 0 && !app_manager_is_app_running());
    assert(launcher_open_app("Hidden") == ESP_OK); pump();
    app_manager_exit_app(); /* Force-home must cancel this pending back request. */
    launcher_return_home(); pump();
    assert(s_starts == 1 && s_stops == 1);
    assert(app_manager_init() == ESP_OK && app_manager_get_num_apps() == 2);
    assert(launcher_open_app("Settings") == ESP_OK); pump();
    lv_obj_t *active = lv_screen_active();
    launcher_home_ui(); /* Direct home rendering must not hide a running app. */
    assert(lv_screen_active() == active);
    launcher_return_home(); pump();
    assert(test_flushes > 0);
    puts("PASS: real uilv landscape flush, corner pixels, launcher, Settings, brightness, back/home, repeat/cancel lifecycle");
    return 0;
}
