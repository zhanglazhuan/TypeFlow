/* TypeFlow 显示偏好；storage_init() 初始化 NVS 后调用。 */
#include "settings.h"
#include "nvs.h"
#include "sdkconfig.h"
#include <stdbool.h>
static bool s_ready;
static uint8_t s_brightness = CONFIG_DISPLAY_HD69001_BACKLIGHT_PERCENT;

esp_err_t settings_init(void)
{
    if (s_ready) return ESP_OK;
    nvs_handle_t handle;
    esp_err_t err = nvs_open("tf_display", NVS_READWRITE, &handle);
    if (err != ESP_OK) return err;
    uint8_t stored;
    err = nvs_get_u8(handle, "brightness", &stored);
    if (err == ESP_OK && stored >= 1 && stored <= 100) s_brightness = stored;
    nvs_close(handle);
    if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) return err;
    s_ready = true;
    return ESP_OK;
}
uint8_t settings_get_brightness(void) { return s_brightness; }
esp_err_t settings_set_brightness(uint8_t percent)
{
    if (!s_ready) return ESP_ERR_INVALID_STATE;
    if (percent < 1 || percent > 100) return ESP_ERR_INVALID_ARG;
    if (percent == s_brightness) return ESP_OK;
    nvs_handle_t handle;
    esp_err_t err = nvs_open("tf_display", NVS_READWRITE, &handle);
    if (err != ESP_OK) return err;
    err = nvs_set_u8(handle, "brightness", percent);
    if (err == ESP_OK) err = nvs_commit(handle);
    nvs_close(handle);
    if (err == ESP_OK) s_brightness = percent;
    return err;
}
