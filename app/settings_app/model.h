#pragma once
#include "hal.h"
typedef struct { settings_hal_info_t info; uint8_t brightness; } SettingsModel;
void settings_model_init(SettingsModel *model);
esp_err_t settings_model_preview(SettingsModel *model, uint8_t percent);
esp_err_t settings_model_save(SettingsModel *model);
