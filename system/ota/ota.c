/* Derived from NomadCast (MIT), adapted for TypeFlow / ESP-IDF 5.5. */
#include "ota.h"
#include "ota_version.h"
#include "esp_log.h"
#include "esp_https_ota.h"
#include "esp_ota_ops.h"
#include "esp_app_desc.h"
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_system.h"
#include "cJSON.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdlib.h>
#include <string.h>

static const char *TAG = "ota";
static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;
static bool s_installing, s_auto_running;

static bool valid_url(const char *url)
{
    if (!url) return false;
    if (strncmp(url, "https://", 8) == 0 && url[8]) return true;
#if CONFIG_TYPEFLOW_OTA_ALLOW_HTTP
    if (strncmp(url, "http://", 7) == 0 && url[7]) return true;
#endif
    return false;
}

bool ota_is_supported(void)
{
    const esp_partition_t *running = esp_ota_get_running_partition();
    const esp_partition_t *next = esp_ota_get_next_update_partition(NULL);
    return running && next && next->address != running->address &&
        esp_partition_find_first(ESP_PARTITION_TYPE_DATA,
                                 ESP_PARTITION_SUBTYPE_DATA_OTA, NULL);
}

esp_err_t ota_init(void)
{
    const esp_app_desc_t *desc = esp_app_get_description();
    ESP_LOGI(TAG, "%s v%s; OTA slots: %s", desc->project_name, desc->version,
             ota_is_supported() ? "available" : "unavailable");
    return ESP_OK;
}

esp_err_t ota_confirm_running(void)
{
#if CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE
    esp_ota_img_states_t state;
    const esp_partition_t *running = esp_ota_get_running_partition();
    if (!running) return ESP_ERR_NOT_FOUND;
    esp_err_t err = esp_ota_get_state_partition(running, &state);
    if (err == ESP_ERR_NOT_FOUND || err == ESP_ERR_NOT_SUPPORTED) return ESP_OK;
    if (err != ESP_OK) return err;
    if (state == ESP_OTA_IMG_PENDING_VERIFY)
        return esp_ota_mark_app_valid_cancel_rollback();
#endif
    return ESP_OK;
}

typedef struct {
    char buffer[4096];
    size_t len;
    bool overflow;
} manifest_ctx_t;

static esp_err_t manifest_http_handler(esp_http_client_event_t *evt)
{
    manifest_ctx_t *ctx = evt->user_data;
    if (evt->event_id == HTTP_EVENT_ON_DATA && evt->data_len > 0) {
        if ((size_t)evt->data_len >= sizeof(ctx->buffer) - ctx->len) {
            ctx->overflow = true;
            return ESP_FAIL;
        }
        memcpy(ctx->buffer + ctx->len, evt->data, evt->data_len);
        ctx->len += evt->data_len;
        ctx->buffer[ctx->len] = 0;
    }
    return ESP_OK;
}

static const char *string_field(cJSON *root, const char *name)
{
    cJSON *item = cJSON_GetObjectItemCaseSensitive(root, name);
    return cJSON_IsString(item) ? item->valuestring : NULL;
}

void ota_check(const char *url, ota_check_cb_t cb, void *user_data)
{
    if (!cb) return;
    if (!url || !url[0]) url = OTA_DEFAULT_MANIFEST_URL;
    ota_check_result_t result = OTA_CHECK_ERROR_NETWORK;
    cJSON *root = NULL;
    manifest_ctx_t *ctx = NULL;
    const char *version = NULL, *change = NULL, *firmware = NULL, *date = NULL;
    if (!url[0]) { result = OTA_CHECK_ERROR_NO_URL; goto done; }
    if (!valid_url(url)) goto done;
    ctx = calloc(1, sizeof(*ctx));
    if (!ctx) goto done;
    esp_http_client_config_t cfg = {
        .url = url, .event_handler = manifest_http_handler, .user_data = ctx,
        .timeout_ms = 15000, .buffer_size = 2048,
        .crt_bundle_attach = esp_crt_bundle_attach,
        .disable_auto_redirect = true,
    };
    esp_http_client_handle_t client = esp_http_client_init(&cfg);
    if (!client) goto done;
    esp_err_t err = esp_http_client_perform(client);
    int status = esp_http_client_get_status_code(client);
    esp_http_client_cleanup(client);
    if (ctx->overflow) { result = OTA_CHECK_ERROR_PARSE; goto done; }
    if (err != ESP_OK || status != 200) goto done;
    result = OTA_CHECK_ERROR_PARSE;
    root = cJSON_ParseWithLengthOpts(ctx->buffer, ctx->len + 1, NULL, true);
    if (!cJSON_IsObject(root)) goto done;
    version = string_field(root, "version");
    firmware = string_field(root, "url");
    change = string_field(root, "changelog");
    date = string_field(root, "date");
    if (!version || !version[0] || strlen(version) >= sizeof(((esp_app_desc_t *)0)->version) ||
        !valid_url(firmware)) { version = firmware = change = date = NULL; goto done; }
    result = ota_version_compare(version, esp_app_get_description()->version) > 0
             ? OTA_CHECK_UPDATE_AVAILABLE : OTA_CHECK_UP_TO_DATE;
done:
    cb(result, version, change ? change : "", firmware, date ? date : "", user_data);
    cJSON_Delete(root);
    free(ctx);
}

bool ota_perform(const char *url, ota_progress_cb_t cb, void *user_data)
{
    if (!valid_url(url) || !ota_is_supported()) return false;
    portENTER_CRITICAL(&s_lock);
    bool busy = s_installing;
    if (!busy) s_installing = true;
    portEXIT_CRITICAL(&s_lock);
    if (busy) return false;
    bool success = false;
    esp_https_ota_handle_t handle = NULL;
    esp_http_client_config_t http = {
        .url = url, .timeout_ms = 120000, .buffer_size = 4096,
        .crt_bundle_attach = esp_crt_bundle_attach, .disable_auto_redirect = true,
    };
    esp_https_ota_config_t cfg = { .http_config = &http };
    esp_err_t err = esp_https_ota_begin(&cfg, &handle);
    if (err != ESP_OK) goto done;
    esp_app_desc_t image;
    err = esp_https_ota_get_img_desc(handle, &image);
    if (err != ESP_OK) goto done;
    if (memcmp(image.project_name, esp_app_get_description()->project_name,
               sizeof(image.project_name)) != 0) {
        ESP_LOGE(TAG, "Image belongs to another project");
        err = ESP_ERR_INVALID_ARG;
        goto done;
    }
    if (cb) cb(0, user_data);
    int last = 0;
    do {
        err = esp_https_ota_perform(handle);
        int total = esp_https_ota_get_image_size(handle);
        int written = esp_https_ota_get_image_len_read(handle);
        int percent = total > 0 && written > 0 ? (int)(written * 100LL / total) : 0;
        if (percent > 99) percent = 99;
        if (cb && percent > last) { cb(percent, user_data); last = percent; }
        taskYIELD();
    } while (err == ESP_ERR_HTTPS_OTA_IN_PROGRESS);
    if (err != ESP_OK) goto done;
    if (!esp_https_ota_is_complete_data_received(handle)) {
        err = ESP_FAIL;
        goto done;
    }
    err = esp_https_ota_finish(handle);
    handle = NULL; /* finish consumes the handle, including on failure. */
    success = err == ESP_OK;
    if (success && cb) cb(100, user_data);
done:
    if (handle) esp_https_ota_abort(handle);
    if (!success) ESP_LOGE(TAG, "Installation failed: %s", esp_err_to_name(err));
    portENTER_CRITICAL(&s_lock);
    s_installing = false;
    portEXIT_CRITICAL(&s_lock);
    return success;
}

static void auto_update_cb(ota_check_result_t result, const char *version,
    const char *change, const char *url, const char *date, void *user_data)
{
    (void)version; (void)change; (void)date; (void)user_data;
    if (result == OTA_CHECK_UPDATE_AVAILABLE && ota_perform(url, NULL, NULL)) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        esp_restart();
    }
}

static void auto_update_task(void *arg)
{
    ota_check(arg, auto_update_cb, NULL);
    free(arg);
    portENTER_CRITICAL(&s_lock);
    s_auto_running = false;
    portEXIT_CRITICAL(&s_lock);
    vTaskDelete(NULL);
}

void ota_auto_update_check(const char *url)
{
    if (!url || !url[0]) url = OTA_DEFAULT_MANIFEST_URL;
    if (!valid_url(url) || !ota_is_supported()) return;
    char *copy = strdup(url);
    if (!copy) return;
    portENTER_CRITICAL(&s_lock);
    bool busy = s_auto_running;
    if (!busy) s_auto_running = true;
    portEXIT_CRITICAL(&s_lock);
    if (busy) { free(copy); return; }
    if (xTaskCreate(auto_update_task, "ota_auto", 8192, copy, 5, NULL) != pdPASS) {
        free(copy);
        portENTER_CRITICAL(&s_lock);
        s_auto_running = false;
        portEXIT_CRITICAL(&s_lock);
        ESP_LOGE(TAG, "Failed to create update task");
    }
}
