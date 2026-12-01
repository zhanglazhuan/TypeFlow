#include "launcher.h"
#include "app_manager.h"
#include "uilv.h"

esp_err_t launcher_init(void)
{
    if (!uilv_is_owner_task()) return ESP_ERR_INVALID_STATE;
    lv_display_t *display = uilv_get_display();
    if (!display || lv_display_get_horizontal_resolution(display) != 1424 ||
        lv_display_get_vertical_resolution(display) != 280) return ESP_ERR_NOT_SUPPORTED;
    launcher_home_ui();
    return launcher_get_home_screen() ? ESP_OK : ESP_ERR_NO_MEM;
}
esp_err_t launcher_open_app(const char *name)
{
    if (!uilv_is_owner_task()) return ESP_ERR_INVALID_STATE;
    return app_manager_show(launcher_on_app_close, launcher_get_home_screen(), NULL, name);
}
void launcher_on_app_close(void) { launcher_home_ui(); }
void launcher_return_home(void)
{
    if (!uilv_is_owner_task()) return;
    if (app_manager_is_app_running()) app_manager_delete();
    else launcher_home_ui();
}
void launcher_send_key(uint32_t key)
{
    if (!uilv_is_owner_task()) return;
    lv_group_t *group = lv_group_get_default();
    if (key == LV_KEY_ESC) { app_manager_exit_app(); return; }
    if (!group) return;
    lv_obj_t *focused = lv_group_get_focused(group);
    if (key == LV_KEY_LEFT || key == LV_KEY_RIGHT) {
        if (focused && lv_obj_check_type(focused, &lv_slider_class)) lv_group_send_data(group, key);
        else if (key == LV_KEY_LEFT) lv_group_focus_prev(group);
        else lv_group_focus_next(group);
        return;
    }
    if (key == LV_KEY_NEXT) lv_group_focus_next(group);
    else if (key == LV_KEY_PREV) lv_group_focus_prev(group);
    else if (key == LV_KEY_ENTER) {
        if (focused && !lv_obj_has_state(focused, LV_STATE_DISABLED))
            lv_obj_send_event(focused, lv_obj_check_type(focused, &lv_slider_class)
                              ? LV_EVENT_RELEASED : LV_EVENT_CLICKED, NULL);
    } else lv_group_send_data(group, key);
}

bool launcher_handle_input(const input_event_t *event)
{
    if (!event || !uilv_is_owner_task()) return false;
    uint32_t key;
    switch (event->key) {
    case INPUT_KEY_ARROW_LEFT: key = LV_KEY_LEFT; break;
    case INPUT_KEY_ARROW_RIGHT: key = LV_KEY_RIGHT; break;
    case INPUT_KEY_ARROW_UP: key = LV_KEY_PREV; break;
    case INPUT_KEY_ARROW_DOWN: key = LV_KEY_NEXT; break;
    case INPUT_KEY_TAB: key = event->modifiers & INPUT_MOD_SHIFT ? LV_KEY_PREV : LV_KEY_NEXT; break;
    case INPUT_KEY_ENTER: case INPUT_KEY_SPACE: key = LV_KEY_ENTER; break;
    case INPUT_KEY_ESC: key = LV_KEY_ESC; break;
    default: return false;
    }
    if (event->pressed) launcher_send_key(key);
    return true;
}
