#include "controller.h"
#include "app_manager.h"
#include <stdint.h>
static SettingsModel *s_model;
static SettingsView *s_view;
void settings_controller_attach(SettingsModel *model, SettingsView *view) { s_model = model; s_view = view; }
void settings_controller_detach(void) { s_model = NULL; s_view = NULL; }
void settings_controller_select(lv_event_t *event)
{
    if (!s_view) return;
    settings_page_t page = (settings_page_t)(uintptr_t)lv_event_get_user_data(event);
    settings_hal_read_info(&s_model->info);
    settings_view_select(s_view, s_model, page);
}
void settings_controller_preview(lv_event_t *event)
{
    if (!s_view) return;
    uint8_t value = lv_slider_get_value(lv_event_get_target(event));
    esp_err_t err = settings_model_preview(s_model, value);
    if (err != ESP_OK)
        lv_slider_set_value(lv_event_get_target(event), s_model->brightness, LV_ANIM_OFF);
    settings_view_set_brightness(s_view, s_model->brightness,
                                 err == ESP_OK ? "松开后保存" : "亮度调整失败");
}
void settings_controller_save(lv_event_t *event)
{
    (void)event;
    if (!s_view) return;
    esp_err_t err = settings_model_save(s_model);
    settings_view_set_brightness(s_view, s_model->brightness, err == ESP_OK ? "已保存" : "保存失败，请重试");
}
void settings_controller_home(lv_event_t *event) { (void)event; app_manager_delete(); }
bool settings_controller_back(void)
{
    if (s_view && s_view->page != SETTINGS_DISPLAY) {
        settings_view_select(s_view, s_model, SETTINGS_DISPLAY);
        return true;
    }
    return false;
}
