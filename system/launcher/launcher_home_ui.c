/* 横向应用条按注册表生成；页面保留，应用退出后复用，避免反复创建 screen。 */
#include "launcher.h"
#include "app_manager.h"
#include "uilv.h"
#include "esp_app_desc.h"

static lv_obj_t *s_home, *s_apps, *s_count;
static lv_group_t *s_group;
static int s_registered = -1;

static lv_obj_t *text(lv_obj_t *parent, const char *value, int x, int y, uint32_t color)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, value);
    lv_obj_set_pos(label, x, y);
    lv_obj_set_style_text_color(label, lv_color_hex(color), 0);
    lv_obj_set_style_text_font(label, g_cjk_font, 0);
    return label;
}
static void open_app(lv_event_t *event)
{
    const application_t *app = lv_event_get_user_data(event);
    if (app) launcher_open_app(app->name);
}
static void create_card(application_t *app)
{
    lv_obj_t *card = lv_button_create(s_apps);
    lv_obj_set_size(card, 160, 172);
    lv_obj_set_style_bg_color(card, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(card, 18, 0);
    lv_obj_set_style_shadow_width(card, 0, 0);
    lv_obj_set_style_border_width(card, 0, 0);
    lv_obj_set_style_pad_all(card, 0, 0);
    lv_obj_set_style_outline_color(card, lv_color_hex(0x3A8B91), LV_STATE_FOCUS_KEY);
    lv_obj_set_style_outline_width(card, 2, LV_STATE_FOCUS_KEY);
    lv_obj_remove_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(card, open_app, LV_EVENT_CLICKED, app);
    lv_group_add_obj(s_group, card);
    lv_obj_t *tile = lv_obj_create(card);
    lv_obj_set_size(tile, 72, 72);
    lv_obj_set_pos(tile, 16, 14);
    lv_obj_set_style_bg_color(tile, lv_color_hex(app->accent_color ? app->accent_color : 0xDBE7E9), 0);
    lv_obj_set_style_bg_opa(tile, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(tile, 19, 0);
    lv_obj_set_style_border_width(tile, 0, 0);
    lv_obj_remove_flag(tile, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    if (app->icon) {
        lv_obj_t *icon = lv_image_create(tile);
        lv_image_set_src(icon, app->icon);
        lv_obj_set_style_image_recolor(icon, lv_color_hex(0x183D45), 0);
        lv_obj_set_style_image_recolor_opa(icon, LV_OPA_COVER, 0);
        lv_image_set_scale(icon, 205); /* 原 60px 图标在 72px 入口中显示约 48px。 */
        lv_obj_center(icon);
    } else {
        lv_obj_t *icon = text(tile, LV_SYMBOL_DIRECTORY, 0, 0, 0x183D45);
        lv_obj_center(icon);
    }
    text(card, app->display_name ? app->display_name : app->name, 16, 102, 0x142E37);
    lv_obj_t *description = text(card, app->description ? app->description : "", 16, 134, 0x6C7D86);
    lv_obj_set_width(description, 132);
    lv_label_set_long_mode(description, LV_LABEL_LONG_DOT);
}
void launcher_home_ui(void)
{
    if (!uilv_is_owner_task() || app_manager_is_app_running()) return;
    if (!s_home) {
        s_home = lv_obj_create(NULL);
        s_group = lv_group_create();
        lv_obj_remove_flag(s_home, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_style_bg_color(s_home, lv_color_hex(0xF2F5F6), 0);
        lv_obj_t *brand = lv_obj_create(s_home);
        lv_obj_set_pos(brand, 20, 20);
        lv_obj_set_size(brand, 296, 240);
        lv_obj_set_style_bg_color(brand, lv_color_hex(0x163B43), 0);
        lv_obj_set_style_bg_opa(brand, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(brand, 22, 0);
        lv_obj_set_style_border_width(brand, 0, 0);
        lv_obj_set_style_pad_all(brand, 0, 0);
        lv_obj_remove_flag(brand, LV_OBJ_FLAG_SCROLLABLE);
        text(brand, "你的输入空间", 24, 24, 0xA6D7D2);
        lv_obj_t *title = text(brand, "TypeFlow", 24, 64, 0xFFFFFF);
        lv_obj_set_style_text_font(title, &lv_font_montserrat_28, 0);
        text(brand, "从一个应用开始", 24, 116, 0xD3E5E5);
        lv_obj_t *version = text(brand, "", 24, 192, 0x96B7BD);
        lv_label_set_text_fmt(version, "v%s", esp_app_get_description()->version);
        text(s_home, "应用", 348, 25, 0x142E37);
        s_count = text(s_home, "", 1274, 25, 0x71848C);
        s_apps = lv_obj_create(s_home);
        lv_obj_remove_style_all(s_apps);
        lv_obj_set_pos(s_apps, 344, 74);
        lv_obj_set_size(s_apps, 1056, 190);
        lv_obj_set_style_pad_all(s_apps, 4, 0);
        lv_obj_set_style_pad_column(s_apps, 16, 0);
        lv_obj_set_flex_flow(s_apps, LV_FLEX_FLOW_ROW);
        lv_obj_set_scroll_dir(s_apps, LV_DIR_HOR);
        lv_obj_set_scrollbar_mode(s_apps, LV_SCROLLBAR_MODE_AUTO);
    }
    int count = app_manager_get_num_apps();
    if (count != s_registered) {
        lv_obj_clean(s_apps);
        int visible = 0;
        for (int i = 0; i < count; ++i) {
            application_t *app = app_manager_get_app(i);
            if (!app->hidden) { create_card(app); ++visible; }
        }
        lv_label_set_text_fmt(s_count, "%d 个应用", visible);
        if (!visible) text(s_apps, "还没有应用", 4, 32, 0x71848C);
        s_registered = count;
    }
    lv_group_set_default(s_group);
    for (lv_indev_t *indev = lv_indev_get_next(NULL); indev; indev = lv_indev_get_next(indev)) {
        if (lv_indev_get_type(indev) == LV_INDEV_TYPE_KEYPAD || lv_indev_get_type(indev) == LV_INDEV_TYPE_ENCODER)
            lv_indev_set_group(indev, s_group);
    }
    lv_screen_load(s_home);
}
lv_obj_t *launcher_get_home_screen(void) { return s_home; }
