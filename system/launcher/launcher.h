/* 参考 NomadCast 的应用入口，适配 1424x280 横屏。无账号认证。 */
#pragma once
#include "esp_err.h"
#include "lvgl.h"
#include "input.h"
#ifdef __cplusplus
extern "C" {
#endif
esp_err_t launcher_init(void);
esp_err_t launcher_open_app(const char *name);
void launcher_return_home(void);
void launcher_on_app_close(void);
void launcher_home_ui(void);
lv_obj_t *launcher_get_home_screen(void);
/* 在 UI 所有者任务中送入 LV_KEY_*；可用于尚待接入的键盘/触摸后端。 */
void launcher_send_key(uint32_t key);
/* UI 任务调用；true 表示已处理导航按键，false 留给当前业务。 */
bool launcher_handle_input(const input_event_t *event);
#ifdef __cplusplus
}
#endif
