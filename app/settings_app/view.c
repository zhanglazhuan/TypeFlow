/* 280px 高度内的四个设置分区，无竖屏列表和占位网络操作。 */
#include "view.h"
#include "controller.h"
#include "uilv.h"
#include <stdio.h>
#include <string.h>

static lv_obj_t *label(lv_obj_t *parent, const char *text, int x, int y, uint32_t color)
{
    lv_obj_t *obj = lv_label_create(parent);
    lv_label_set_text(obj, text);
    lv_obj_set_pos(obj, x, y);
    lv_obj_set_style_text_font(obj, g_cjk_font, 0);
    lv_obj_set_style_text_color(obj, lv_color_hex(color), 0);
    return obj;
}
static void size_text(char *buf, size_t size, uint32_t bytes)
{
    if (!bytes) snprintf(buf, size, "未分配");
    else snprintf(buf, size, "%.1f MiB", (double)bytes / (1024 * 1024));
}
static void info_pair(lv_obj_t *parent, const char *title, const char *value, int x, int y)
{
    label(parent, title, x, y, 0x71848C);
    label(parent, value, x, y + 30, 0x163B43);
}
static void display_page(SettingsView *view, const SettingsModel *model)
{
    lv_obj_t *content = view->content;
    label(content, "屏幕亮度", 0, 0, 0x163B43);
    view->value = label(content, "", 620, 0, 0x163B43);
    lv_obj_set_style_text_font(view->value, &lv_font_montserrat_28, 0);
    view->slider = lv_slider_create(content);
    lv_obj_set_pos(view->slider, 10, 64);
    lv_obj_set_size(view->slider, 678, 12);
    lv_slider_set_range(view->slider, 1, 100);
    lv_slider_set_value(view->slider, model->brightness, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(view->slider, lv_color_hex(0x3A8B91), LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(view->slider, lv_color_hex(0x3A8B91), LV_PART_KNOB);
    lv_obj_add_event_cb(view->slider, settings_controller_preview, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_event_cb(view->slider, settings_controller_save, LV_EVENT_RELEASED, NULL);
    lv_obj_add_event_cb(view->slider, settings_controller_save, LV_EVENT_PRESS_LOST, NULL);
    view->save_status = label(content, "拖动以调整亮度", 0, 112, 0x71848C);
    info_pair(content, "桌面方向", "横屏", 814, 2);
    label(content, "调整会立即生效", 814, 112, 0x71848C);
    settings_view_set_brightness(view, model->brightness, "拖动以调整亮度");
}
void settings_view_set_brightness(SettingsView *view, uint8_t value, const char *message)
{
    if (view->value) lv_label_set_text_fmt(view->value, "%u%%", value);
    if (view->save_status) lv_label_set_text(view->save_status, message);
}
void settings_view_select(SettingsView *view, const SettingsModel *model, settings_page_t page)
{
    if (page < SETTINGS_DISPLAY || page >= SETTINGS_PAGE_COUNT) return;
    view->page = page;
    view->slider = view->value = view->save_status = NULL;
    lv_obj_clean(view->content);
    for (int i = 0; i < SETTINGS_PAGE_COUNT; ++i) {
        if (i == page) lv_obj_add_state(view->tabs[i], LV_STATE_CHECKED);
        else lv_obj_remove_state(view->tabs[i], LV_STATE_CHECKED);
    }
    const settings_hal_info_t *info = &model->info;
    char buffer[64];
    switch (page) {
    case SETTINGS_DISPLAY: display_page(view, model); break;
    case SETTINGS_STORAGE:
        size_text(buffer, sizeof(buffer), info->flash_bytes);
        info_pair(view->content, "设备存储", buffer, 0, 0);
        size_text(buffer, sizeof(buffer), info->dict_bytes);
        info_pair(view->content, "词库分区", buffer, 370, 0);
        size_text(buffer, sizeof(buffer), info->user_bytes);
        info_pair(view->content, "用户词库分区", buffer, 740, 0);
        label(view->content, "显示已分配容量，词库内容由输入法管理", 0, 112, 0x71848C);
        break;
    case SETTINGS_UPDATE:
        snprintf(buffer, sizeof(buffer), "v%s", info->version);
        info_pair(view->content, "当前版本", buffer, 0, 0);
        info_pair(view->content, "固件升级分区", info->ota_supported ? "可用" : "未配置", 370, 0);
        info_pair(view->content, "更新服务", info->update_configured ? "已配置" : "未配置", 740, 0);
        label(view->content, "更新需要可用的网络连接", 0, 112, 0x71848C);
        break;
    case SETTINGS_ABOUT:
        info_pair(view->content, "设备", "TypeFlow", 0, 0);
        info_pair(view->content, "处理器", "ESP32-P4", 370, 0);
        snprintf(buffer, sizeof(buffer), "v%s", info->version);
        info_pair(view->content, "软件版本", buffer, 740, 0);
        snprintf(buffer, sizeof(buffer), "可用内存  %lu KiB  /  外部内存  %lu KiB",
                 (unsigned long)(info->heap_free / 1024), (unsigned long)(info->psram_free / 1024));
        label(view->content, buffer, 0, 112, 0x71848C);
        break;
    default: break;
    }
}
void settings_view_create(SettingsView *view, const SettingsModel *model, lv_obj_t *root)
{
    memset(view, 0, sizeof(*view));
    view->root = root;
    lv_obj_set_style_bg_color(root, lv_color_hex(0xF2F5F6), 0);
    lv_obj_remove_flag(root, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *home = lv_button_create(root);
    lv_obj_set_pos(home, 20, 18);
    lv_obj_set_size(home, 48, 36);
    lv_obj_set_style_bg_color(home, lv_color_hex(0xE1E9EB), 0);
    lv_obj_set_style_shadow_width(home, 0, 0);
    lv_obj_t *home_icon = label(home, LV_SYMBOL_HOME, 0, 0, 0x163B43);
    lv_obj_center(home_icon);
    lv_obj_add_event_cb(home, settings_controller_home, LV_EVENT_CLICKED, NULL);
    label(root, "设置", 88, 26, 0x163B43);
    label(root, "让 TypeFlow 更适合你", 224, 26, 0x71848C);
    const char *names[] = { "显示", "存储", "更新", "关于" };
    for (int i = 0; i < SETTINGS_PAGE_COUNT; ++i) {
        lv_obj_t *tab = lv_button_create(root);
        view->tabs[i] = tab;
        lv_obj_set_pos(tab, 20, 72 + i * 46);
        lv_obj_set_size(tab, 180, 38);
        lv_obj_set_style_bg_color(tab, lv_color_hex(0xF2F5F6), 0);
        lv_obj_set_style_bg_color(tab, lv_color_hex(0xDCECE8), LV_STATE_CHECKED);
        lv_obj_set_style_shadow_width(tab, 0, 0);
        lv_obj_set_style_radius(tab, 10, 0);
        lv_obj_t *title = label(tab, names[i], 0, 0, 0x163B43);
        lv_obj_center(title);
        lv_obj_add_event_cb(tab, settings_controller_select, LV_EVENT_CLICKED, (void *)(uintptr_t)i);
    }
    view->content = lv_obj_create(root);
    lv_obj_set_pos(view->content, 224, 72);
    lv_obj_set_size(view->content, 1180, 188);
    lv_obj_set_style_bg_color(view->content, lv_color_white(), 0);
    lv_obj_set_style_radius(view->content, 18, 0);
    lv_obj_set_style_border_width(view->content, 0, 0);
    lv_obj_set_style_pad_all(view->content, 20, 0);
    lv_obj_remove_flag(view->content, LV_OBJ_FLAG_SCROLLABLE);
    settings_view_select(view, model, SETTINGS_DISPLAY);
}
