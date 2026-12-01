#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#include <time.h>
#define mkdir(path,mode) _mkdir(path)
static inline struct tm *mock_localtime_r(const time_t *now, struct tm *out)
{ *out = *localtime(now); return out; }
#define localtime_r mock_localtime_r
#endif

#define CONFIG_TYPEFLOW_OTA_MANIFEST_URL ""
#define CONFIG_TYPEFLOW_OTA_ALLOW_HTTP 0
#define CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE 1
typedef int esp_err_t;
enum { ESP_OK = 0, ESP_FAIL = -1, ESP_ERR_NOT_FOUND = 1, ESP_ERR_NOT_SUPPORTED,
       ESP_ERR_INVALID_ARG, ESP_ERR_HTTPS_OTA_IN_PROGRESS, ESP_ERR_NO_MEM, ESP_ERR_INVALID_STATE };
const char *esp_err_to_name(esp_err_t err);
void mock_log(const char *tag, const char *format, ...);
#define ESP_LOGI(tag,...) mock_log(tag,__VA_ARGS__)
#define ESP_LOGE(tag,...) mock_log(tag,__VA_ARGS__)
#define ESP_LOGW(tag,...) mock_log(tag,__VA_ARGS__)

typedef int portMUX_TYPE;
#define portMUX_INITIALIZER_UNLOCKED 0
#define portENTER_CRITICAL(lock) (++*(lock))
#define portEXIT_CRITICAL(lock) (--*(lock))
#define pdMS_TO_TICKS(ms) (ms)
#define pdPASS 1
#define taskYIELD() ((void)0)
int xTaskCreate(void (*fn)(void *), const char *name, unsigned stack, void *arg,
                unsigned priority, void *handle);
void vTaskDelete(void *task);
void vTaskDelay(unsigned ticks);
void esp_restart(void);

typedef struct { uint32_t address; } esp_partition_t;
enum { ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_OTA };
typedef enum { ESP_OTA_IMG_VALID, ESP_OTA_IMG_PENDING_VERIFY } esp_ota_img_states_t;
const esp_partition_t *esp_ota_get_running_partition(void);
const esp_partition_t *esp_ota_get_next_update_partition(const void *);
const esp_partition_t *esp_partition_find_first(int type, int subtype, const char *label);
esp_err_t esp_ota_get_state_partition(const esp_partition_t *, esp_ota_img_states_t *);
esp_err_t esp_ota_mark_app_valid_cancel_rollback(void);
typedef struct { char project_name[32]; char version[32]; } esp_app_desc_t;
const esp_app_desc_t *esp_app_get_description(void);

enum { HTTP_EVENT_ON_DATA, HTTP_EVENT_ON_FINISH, HTTP_EVENT_ERROR };
typedef struct {
    int event_id;
    void *user_data;
    char *data;
    int data_len;
} esp_http_client_event_t;
typedef struct {
    const char *url;
    esp_err_t (*event_handler)(esp_http_client_event_t *);
    void *user_data;
    int timeout_ms, buffer_size;
    esp_err_t (*crt_bundle_attach)(void *);
    bool disable_auto_redirect;
} esp_http_client_config_t;
typedef esp_http_client_config_t *esp_http_client_handle_t;
esp_http_client_handle_t esp_http_client_init(const esp_http_client_config_t *);
esp_err_t esp_http_client_perform(esp_http_client_handle_t);
int esp_http_client_get_status_code(esp_http_client_handle_t);
esp_err_t esp_http_client_cleanup(esp_http_client_handle_t);
esp_err_t esp_crt_bundle_attach(void *);

typedef void *esp_https_ota_handle_t;
typedef struct { const esp_http_client_config_t *http_config; } esp_https_ota_config_t;
esp_err_t esp_https_ota_begin(const esp_https_ota_config_t *, esp_https_ota_handle_t *);
esp_err_t esp_https_ota_get_img_desc(esp_https_ota_handle_t, esp_app_desc_t *);
esp_err_t esp_https_ota_perform(esp_https_ota_handle_t);
int esp_https_ota_get_image_size(esp_https_ota_handle_t);
int esp_https_ota_get_image_len_read(esp_https_ota_handle_t);
bool esp_https_ota_is_complete_data_received(esp_https_ota_handle_t);
esp_err_t esp_https_ota_finish(esp_https_ota_handle_t);
esp_err_t esp_https_ota_abort(esp_https_ota_handle_t);

extern const char *mock_body, *mock_image_project;
extern int mock_status, mock_http_error, mock_chunk_bytes, mock_cleanup_count;
extern int mock_finish_error, mock_install_error, mock_aborts, mock_finishes;
extern int mock_task_calls, mock_confirms;
extern bool mock_supported, mock_complete;
extern esp_ota_img_states_t mock_state;
void mock_reset(void);

#define CONFIG_TYPEFLOW_LOG_RING_LINES 64
#define CONFIG_TYPEFLOW_LOG_LINE_BYTES 384
#define CONFIG_TYPEFLOW_LOG_DIRECTORY ""
#define MALLOC_CAP_SPIRAM 1
#define MALLOC_CAP_INTERNAL 2
#define MALLOC_CAP_8BIT 4
#define portMAX_DELAY 0xffffffffu
#define pdTRUE 1
typedef int *SemaphoreHandle_t;
SemaphoreHandle_t xSemaphoreCreateMutex(void);
int xSemaphoreTake(SemaphoreHandle_t, unsigned ticks);
int xSemaphoreGive(SemaphoreHandle_t);
void *heap_caps_calloc_prefer(size_t n, size_t size, size_t choices, ...);
uint32_t esp_random(void);
int64_t esp_timer_get_time(void);
typedef void *esp_timer_handle_t;
typedef struct { void (*callback)(void *); void *arg; const char *name; } esp_timer_create_args_t;
esp_err_t esp_timer_create(const esp_timer_create_args_t *, esp_timer_handle_t *);
esp_err_t esp_timer_start_periodic(esp_timer_handle_t, uint64_t);
esp_err_t esp_timer_stop(esp_timer_handle_t);
esp_err_t esp_timer_delete(esp_timer_handle_t);

typedef const char *esp_event_base_t;
typedef void (*esp_event_handler_t)(void *, esp_event_base_t, int32_t, void *);
#define ESP_EVENT_DECLARE_BASE(name) extern esp_event_base_t name
#define ESP_EVENT_ANY_ID -1
esp_err_t esp_event_handler_register(esp_event_base_t, int32_t, esp_event_handler_t, void *);
extern int mock_registrations, mock_wifi_connections;
void mock_dispatch_event(int32_t id, void *payload);
