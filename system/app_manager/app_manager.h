/* 参考 NomadCast (MIT)：应用注册与 LVGL 页面生命周期。 */
#pragma once
#include "esp_err.h"
#include "lvgl.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef void (*app_start_fn)(lv_obj_t *root, lv_group_t *group);
typedef void (*app_stop_fn)(void);
typedef bool (*app_back_fn)(void);
typedef void (*on_app_manager_close_fn)(void);
typedef enum { APP_CATEGORY_ROOT, APP_CATEGORY_TOOLS, APP_CATEGORY_SYSTEM } app_category_t;
typedef enum { APP_STATE_STOPPED, APP_STATE_STARTING, APP_STATE_UI_VISIBLE } app_state_t;
typedef struct application_t {
    const char *name;              /* 稳定 ID，用于启动和去重 */
    const char *display_name;
    const char *description;
    const lv_image_dsc_t *icon;
    uint32_t accent_color;
    app_start_fn start_func;
    app_stop_fn stop_func;
    app_back_fn back_func;         /* true 表示消费返回，保留应用 */
    bool hidden;
    app_category_t category;
    app_state_t current_state;
} application_t;
/* 所有 API 在 uilv 所有者任务调用。注册描述符须保持静态有效。
 * manager 拥有应用 screen/group，应用只构建 root 内部内容并清理自己的状态。 */
esp_err_t app_manager_init(void);
esp_err_t app_manager_add_application(application_t *app);
esp_err_t app_manager_show(on_app_manager_close_fn close_cb, lv_obj_t *return_screen,
                            lv_group_t *group, const char *app_name);
void app_manager_exit_app(void);   /* 延后处理 back_func，安全用于 LVGL 事件 */
void app_manager_delete(void);     /* 强制关闭，取消待启动/待关闭事件 */
int app_manager_get_num_apps(void);
application_t *app_manager_get_app(int index);
bool app_manager_is_app_running(void);
const char *app_manager_get_current_app_name(void);
app_state_t app_manager_get_app_state(const application_t *app);
#ifdef __cplusplus
}
#endif
