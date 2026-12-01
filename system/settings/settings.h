/*
 * settings — 配置持久化，目前实现显示亮度
 *
 * 显示亮度保存在独立 NVS 命名空间中。
 */
#ifndef SETTINGS_H
#define SETTINGS_H

#include "esp_err.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t settings_init(void);
uint8_t settings_get_brightness(void);
esp_err_t settings_set_brightness(uint8_t percent);

#ifdef __cplusplus
}
#endif

#endif
