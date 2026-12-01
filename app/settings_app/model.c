#include "model.h"
void settings_model_init(SettingsModel *model)
{
    settings_hal_read_info(&model->info);
    model->brightness = settings_hal_get_brightness();
}
esp_err_t settings_model_preview(SettingsModel *model, uint8_t percent)
{
    if (percent < 1 || percent > 100) return ESP_ERR_INVALID_ARG;
    esp_err_t err = settings_hal_preview_brightness(percent);
    if (err == ESP_OK) model->brightness = percent;
    return err;
}
esp_err_t settings_model_save(SettingsModel *model)
{ return settings_hal_save_brightness(model->brightness); }
