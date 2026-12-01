#include "settings_app.h"
#include "app_manager.h"
#include "uilv_assets.h"
#include "controller.h"
#include <string.h>
static SettingsModel s_model;
static SettingsView s_view;
static void start(lv_obj_t *root, lv_group_t *group)
{
    (void)group;
    settings_model_init(&s_model);
    settings_controller_attach(&s_model, &s_view);
    settings_view_create(&s_view, &s_model, root);
}
static void stop(void)
{
    settings_controller_detach();
    memset(&s_view, 0, sizeof(s_view));
}
static application_t s_app = {
    .name = "Settings", .display_name = "设置", .description = "设备与偏好",
    .icon = &ic_settings_60x60, .accent_color = 0xD9EAE7,
    .start_func = start, .stop_func = stop, .back_func = settings_controller_back,
    .category = APP_CATEGORY_SYSTEM,
};
esp_err_t settings_app_register(void) { return app_manager_add_application(&s_app); }
