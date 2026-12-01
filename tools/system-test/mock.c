#include "mock.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

const char *mock_body, *mock_image_project;
int mock_status, mock_http_error, mock_chunk_bytes, mock_cleanup_count;
int mock_finish_error, mock_install_error, mock_aborts, mock_finishes;
int mock_task_calls, mock_confirms;
bool mock_supported, mock_complete;
esp_ota_img_states_t mock_state;
static int s_progress;
static const esp_partition_t s_running = {0x20000}, s_next = {0x320000}, s_data = {0xf000};
static const esp_app_desc_t s_app = { .project_name = "TypeFlow", .version = "0.1.0" };
void mock_reset(void)
{
    mock_body = "{\"version\":\"0.2.0\",\"url\":\"https://example.test/app.bin\"}";
    mock_image_project = "TypeFlow";
    mock_status = 200; mock_http_error = 0; mock_chunk_bytes = 17;
    mock_cleanup_count = mock_finish_error = mock_install_error = 0;
    mock_aborts = mock_finishes = mock_task_calls = mock_confirms = s_progress = 0;
    mock_supported = mock_complete = true;
    mock_state = ESP_OTA_IMG_PENDING_VERIFY;
}
void mock_log(const char *tag, const char *format, ...) {}
const char *esp_err_to_name(esp_err_t err) { return "mock error"; }
int xTaskCreate(void (*fn)(void *), const char *name, unsigned stack, void *arg,
                unsigned priority, void *handle) { ++mock_task_calls; return 0; }
void vTaskDelete(void *task) {}
void vTaskDelay(unsigned ticks) {}
void esp_restart(void) { assert(!"test must never restart"); }
const esp_partition_t *esp_ota_get_running_partition(void) { return &s_running; }
const esp_partition_t *esp_ota_get_next_update_partition(const void *arg)
{ return mock_supported ? &s_next : &s_running; }
const esp_partition_t *esp_partition_find_first(int type, int subtype, const char *label)
{ return mock_supported ? &s_data : NULL; }
esp_err_t esp_ota_get_state_partition(const esp_partition_t *p, esp_ota_img_states_t *s)
{ *s = mock_state; return ESP_OK; }
esp_err_t esp_ota_mark_app_valid_cancel_rollback(void) { ++mock_confirms; return ESP_OK; }
const esp_app_desc_t *esp_app_get_description(void) { return &s_app; }
esp_err_t esp_crt_bundle_attach(void *p) { return ESP_OK; }
esp_http_client_handle_t esp_http_client_init(const esp_http_client_config_t *cfg)
{
    assert(cfg->crt_bundle_attach && cfg->disable_auto_redirect);
    esp_http_client_handle_t handle = malloc(sizeof(*handle));
    assert(handle); *handle = *cfg; return handle;
}
esp_err_t esp_http_client_perform(esp_http_client_handle_t h)
{
    size_t len = strlen(mock_body), pos = 0;
    while (pos < len) {
        size_t count = len - pos < (size_t)mock_chunk_bytes ? len - pos : (size_t)mock_chunk_bytes;
        esp_http_client_event_t event = { HTTP_EVENT_ON_DATA, h->user_data,
                                          (char *)mock_body + pos, (int)count };
        if (h->event_handler(&event) != ESP_OK) return ESP_FAIL;
        pos += count;
    }
    /* Model real event ordering, including cleanup/error after data receipt. */
    esp_http_client_event_t event = { mock_http_error ? HTTP_EVENT_ERROR : HTTP_EVENT_ON_FINISH,
                                      h->user_data, NULL, 0 };
    h->event_handler(&event);
    return mock_http_error ? ESP_FAIL : ESP_OK;
}
int esp_http_client_get_status_code(esp_http_client_handle_t h) { return mock_status; }
esp_err_t esp_http_client_cleanup(esp_http_client_handle_t h)
{ ++mock_cleanup_count; free(h); return ESP_OK; }
esp_err_t esp_https_ota_begin(const esp_https_ota_config_t *cfg, esp_https_ota_handle_t *handle)
{ assert(cfg->http_config->crt_bundle_attach); *handle = malloc(1); s_progress = 0; return ESP_OK; }
esp_err_t esp_https_ota_get_img_desc(esp_https_ota_handle_t h, esp_app_desc_t *desc)
{ memset(desc, 0, sizeof(*desc)); strcpy(desc->project_name, mock_image_project); return ESP_OK; }
esp_err_t esp_https_ota_perform(esp_https_ota_handle_t h)
{ s_progress += 25; return mock_install_error ? ESP_FAIL : s_progress < 100 ? ESP_ERR_HTTPS_OTA_IN_PROGRESS : ESP_OK; }
int esp_https_ota_get_image_size(esp_https_ota_handle_t h) { return 100; }
int esp_https_ota_get_image_len_read(esp_https_ota_handle_t h) { return s_progress; }
bool esp_https_ota_is_complete_data_received(esp_https_ota_handle_t h) { return mock_complete; }
esp_err_t esp_https_ota_finish(esp_https_ota_handle_t h)
{ ++mock_finishes; free(h); return mock_finish_error ? ESP_FAIL : ESP_OK; }
esp_err_t esp_https_ota_abort(esp_https_ota_handle_t h)
{ ++mock_aborts; free(h); return ESP_OK; }

SemaphoreHandle_t xSemaphoreCreateMutex(void) { return calloc(1, sizeof(int)); }
int xSemaphoreTake(SemaphoreHandle_t mutex, unsigned ticks)
{ assert(mutex && !*mutex); *mutex = 1; return pdTRUE; }
int xSemaphoreGive(SemaphoreHandle_t mutex)
{ assert(mutex && *mutex == 1); *mutex = 0; return pdTRUE; }
void *heap_caps_calloc_prefer(size_t n, size_t size, size_t choices, ...) { return calloc(n, size); }
uint32_t esp_random(void) { return 1234; }
int64_t esp_timer_get_time(void) { return 1234567890; }
esp_err_t esp_timer_create(const esp_timer_create_args_t *args, esp_timer_handle_t *handle)
{ *handle = malloc(1); return ESP_OK; }
esp_err_t esp_timer_start_periodic(esp_timer_handle_t h, uint64_t interval) { return ESP_OK; }
esp_err_t esp_timer_stop(esp_timer_handle_t h) { return ESP_OK; }
esp_err_t esp_timer_delete(esp_timer_handle_t h) { free(h); return ESP_OK; }
esp_event_base_t APP_EVENT = "APP_EVENT";
static esp_event_handler_t s_handler;
static void *s_handler_arg;
int mock_registrations, mock_wifi_connections;
esp_err_t app_event_init(void) { return ESP_OK; }
esp_err_t esp_event_handler_register(esp_event_base_t base, int32_t id,
                                   esp_event_handler_t handler, void *arg)
{ ++mock_registrations; s_handler = handler; s_handler_arg = arg; return ESP_OK; }
void mock_dispatch_event(int32_t id, void *payload) { s_handler(s_handler_arg, APP_EVENT, id, payload); }
void log_uploader_start(void) {}
void log_uploader_stop(void) {}
void log_uploader_pause(bool pause) {}
void log_uploader_on_wifi_connected(void) { ++mock_wifi_connections; }
void log_uploader_on_wifi_disconnected(void) {}
