/* NomadCast 生命周期思路；在 TypeFlow 单一 UI 任务中串行执行，不跨线程调用 LVGL。 */
#include "app_manager.h"
#include "uilv.h"
#include <string.h>

#define MAX_APPS 25
static struct {
    bool initialized, closing;
    application_t *apps[MAX_APPS], *current;
    int count;
    lv_obj_t *screen, *return_screen;
    lv_group_t *group, *return_group;
    bool owns_group;
    lv_timer_t *start_timer, *close_timer;
    on_app_manager_close_fn close_cb;
} s_manager;

static void bind_group(lv_group_t *group)
{
    lv_group_set_default(group);
    for (lv_indev_t *indev = lv_indev_get_next(NULL); indev; indev = lv_indev_get_next(indev)) {
        lv_indev_type_t type = lv_indev_get_type(indev);
        if (type == LV_INDEV_TYPE_KEYPAD || type == LV_INDEV_TYPE_ENCODER) lv_indev_set_group(indev, group);
    }
}

esp_err_t app_manager_init(void)
{
    if (!uilv_is_owner_task()) return ESP_ERR_INVALID_STATE;
    s_manager.initialized = true; /* 重复初始化保留已注册应用和运行状态。 */
    return ESP_OK;
}

esp_err_t app_manager_add_application(application_t *app)
{
    if (!uilv_is_owner_task() || !s_manager.initialized) return ESP_ERR_INVALID_STATE;
    if (!app || !app->name || !app->name[0] || !app->start_func) return ESP_ERR_INVALID_ARG;
    for (int i = 0; i < s_manager.count; ++i)
        if (!strcmp(app->name, s_manager.apps[i]->name)) return ESP_ERR_INVALID_STATE;
    if (s_manager.count == MAX_APPS) return ESP_ERR_NO_MEM;
    app->current_state = APP_STATE_STOPPED;
    s_manager.apps[s_manager.count++] = app;
    return ESP_OK;
}

static void start_app(lv_timer_t *timer)
{
    (void)timer;
    s_manager.start_timer = NULL;
    application_t *app = s_manager.current;
    if (!app) return;
    bind_group(s_manager.group);
    lv_screen_load(s_manager.screen);
    app->current_state = APP_STATE_UI_VISIBLE;
    app->start_func(s_manager.screen, s_manager.group);
}

esp_err_t app_manager_show(on_app_manager_close_fn close_cb, lv_obj_t *return_screen,
                            lv_group_t *group, const char *name)
{
    if (!uilv_is_owner_task() || !s_manager.initialized || s_manager.closing || s_manager.current)
        return ESP_ERR_INVALID_STATE;
    if (!name) return ESP_ERR_INVALID_ARG;
    application_t *app = NULL;
    for (int i = 0; i < s_manager.count; ++i)
        if (!strcmp(name, s_manager.apps[i]->name)) { app = s_manager.apps[i]; break; }
    if (!app) return ESP_ERR_NOT_FOUND;
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_group_t *app_group = group ? group : lv_group_create();
    if (!screen || !app_group) {
        if (screen) lv_obj_delete(screen);
        if (app_group && !group) lv_group_delete(app_group);
        return ESP_ERR_NO_MEM;
    }
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_timer_t *timer = lv_timer_create(start_app, 1, NULL);
    if (!timer) {
        lv_obj_delete(screen);
        if (!group) lv_group_delete(app_group);
        return ESP_ERR_NO_MEM;
    }
    lv_timer_set_repeat_count(timer, 1);
    s_manager.current = app;
    s_manager.screen = screen;
    s_manager.group = app_group;
    s_manager.owns_group = !group;
    s_manager.return_group = lv_group_get_default();
    s_manager.return_screen = return_screen ? return_screen : lv_screen_active();
    s_manager.close_cb = close_cb;
    s_manager.start_timer = timer;
    app->current_state = APP_STATE_STARTING;
    return ESP_OK;
}

void app_manager_delete(void)
{
    if (!uilv_is_owner_task() || !s_manager.current || s_manager.closing) return;
    s_manager.closing = true;
    if (s_manager.start_timer) { lv_timer_delete(s_manager.start_timer); s_manager.start_timer = NULL; }
    if (s_manager.close_timer) { lv_timer_delete(s_manager.close_timer); s_manager.close_timer = NULL; }
    application_t *app = s_manager.current;
    bool started = app->current_state == APP_STATE_UI_VISIBLE;
    lv_obj_t *screen = s_manager.screen;
    on_app_manager_close_fn callback = s_manager.close_cb;
    app->current_state = APP_STATE_STOPPED;
    if (started && app->stop_func) app->stop_func();
    bind_group(s_manager.return_group);
    if (s_manager.return_screen && lv_obj_is_valid(s_manager.return_screen))
        lv_screen_load(s_manager.return_screen);
    if (s_manager.owns_group) lv_group_delete(s_manager.group);
    s_manager.current = NULL;
    s_manager.screen = s_manager.return_screen = NULL;
    s_manager.group = s_manager.return_group = NULL;
    s_manager.close_cb = NULL;
    s_manager.closing = false;
    /* 先换回首页，再异步删除旧页面；当前点击事件可正常返回。 */
    lv_obj_delete_async(screen);
    if (callback) callback();
}

static void request_back(lv_timer_t *timer)
{
    (void)timer;
    s_manager.close_timer = NULL;
    if (s_manager.current && s_manager.current->current_state == APP_STATE_UI_VISIBLE &&
        s_manager.current->back_func && s_manager.current->back_func()) return;
    app_manager_delete();
}

void app_manager_exit_app(void)
{
    if (!uilv_is_owner_task() || !s_manager.current || s_manager.close_timer) return;
    s_manager.close_timer = lv_timer_create(request_back, 1, NULL);
    if (s_manager.close_timer) lv_timer_set_repeat_count(s_manager.close_timer, 1);
}
int app_manager_get_num_apps(void) { return s_manager.count; }
application_t *app_manager_get_app(int index)
{ return index >= 0 && index < s_manager.count ? s_manager.apps[index] : NULL; }
bool app_manager_is_app_running(void) { return s_manager.current != NULL; }
const char *app_manager_get_current_app_name(void)
{ return s_manager.current ? s_manager.current->name : NULL; }
app_state_t app_manager_get_app_state(const application_t *app)
{ return app ? app->current_state : APP_STATE_STOPPED; }
