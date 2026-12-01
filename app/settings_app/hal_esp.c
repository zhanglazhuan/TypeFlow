#include "hal.h"
#include "settings.h"
#include "display_control.h"
#include "ota.h"
#include "esp_app_desc.h"
#include "esp_system.h"
#include "esp_heap_caps.h"
#include "esp_flash.h"
#include "esp_partition.h"
#include <stdio.h>
#include <string.h>

void settings_hal_read_info(settings_hal_info_t *info)
{
    memset(info, 0, sizeof(*info));
    const esp_app_desc_t *desc = esp_app_get_description();
    snprintf(info->version, sizeof(info->version), "%s", desc->version);
    snprintf(info->project, sizeof(info->project), "%s", desc->project_name);
    snprintf(info->idf_version, sizeof(info->idf_version), "%s", esp_get_idf_version());
    (void)esp_flash_get_size(NULL, &info->flash_bytes);
    const esp_partition_t *dict = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_ANY, "dict");
    const esp_partition_t *user = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_ANY, "userdict");
    if (dict) info->dict_bytes = dict->size;
    if (user) info->user_bytes = user->size;
    info->heap_free = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    info->psram_free = heap_caps_get_free_size(MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    info->ota_supported = ota_is_supported();
    info->update_configured = OTA_DEFAULT_MANIFEST_URL[0] != 0;
}
uint8_t settings_hal_get_brightness(void) { return settings_get_brightness(); }
esp_err_t settings_hal_preview_brightness(uint8_t percent) { return display_control_set_brightness(percent); }
esp_err_t settings_hal_save_brightness(uint8_t percent) { return settings_set_brightness(percent); }
