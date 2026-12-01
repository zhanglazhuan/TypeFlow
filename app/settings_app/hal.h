#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"
typedef struct {
    char version[32], project[32], idf_version[64];
    uint32_t flash_bytes, dict_bytes, user_bytes, heap_free, psram_free;
    bool ota_supported, update_configured;
} settings_hal_info_t;
void settings_hal_read_info(settings_hal_info_t *info);
uint8_t settings_hal_get_brightness(void);
esp_err_t settings_hal_preview_brightness(uint8_t percent);
esp_err_t settings_hal_save_brightness(uint8_t percent);
