/* Derived from NomadCast (MIT). No SD/sleep-monitor/LVGL dependencies. */
#include "log_system.h"
#include "log_uploader.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_heap_caps.h"
#include "esp_random.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "cJSON.h"
#include "sdkconfig.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <dirent.h>
#include <unistd.h>
#include <time.h>
#include <errno.h>

#define RING_LINES CONFIG_TYPEFLOW_LOG_RING_LINES
#define LINE_BYTES CONFIG_TYPEFLOW_LOG_LINE_BYTES
#define MAX_SESSION_BYTES (100 * 1024)
#define MAX_SESSIONS 20
typedef struct { char text[LINE_BYTES]; bool pending; } log_line_t;
static const char *TAG = "log_sys";
static struct {
    log_line_t *ring;
    unsigned head, count;
    SemaphoreHandle_t mutex;
    bool initialized;
    FILE *file;
    char directory[49], session[64];
    size_t file_bytes;
    esp_timer_handle_t timer;
} s_log;
esp_err_t log_capture_init(void);

static void flush_locked(void)
{
    if (!s_log.file) return;
    for (unsigned n = 0; n < s_log.count; ++n) {
        log_line_t *line = &s_log.ring[(s_log.head + RING_LINES - s_log.count + n) % RING_LINES];
        if (!line->pending) continue;
        size_t len = strlen(line->text);
        if (s_log.file_bytes + len > MAX_SESSION_BYTES) {
            line->pending = false; /* Keep RAM events after file size cap. */
            continue;
        }
        if (fwrite(line->text, 1, len, s_log.file) != len) {
            fclose(s_log.file);
            s_log.file = NULL;
            ESP_LOGW(TAG, "File logging stopped after write failure; RAM retained");
            return;
        }
        s_log.file_bytes += len;
        line->pending = false;
    }
    if (fflush(s_log.file) != 0) {
        fclose(s_log.file);
        s_log.file = NULL;
        ESP_LOGW(TAG, "File logging stopped after flush failure; RAM retained");
    }
}

void log_system_flush(void)
{
    if (!s_log.mutex) return;
    xSemaphoreTake(s_log.mutex, portMAX_DELAY);
    flush_locked();
    xSemaphoreGive(s_log.mutex);
}

static void flush_timer_cb(void *arg) { (void)arg; log_system_flush(); }

/* Bounded storage: remove oldest closed sessions, including their cursors.
 * No deletion by wall-clock age: RTC/NTP may not yet be initialized. */
static void purge_old_sessions(void)
{
    for (;;) {
        DIR *dir = opendir(s_log.directory);
        if (!dir) return;
        unsigned count = 0;
        char oldest[64] = "";
        time_t oldest_time = 0;
        struct dirent *ent;
        while ((ent = readdir(dir))) {
            size_t len = strlen(ent->d_name);
            if (len < 6 || len >= sizeof(oldest) || strncmp(ent->d_name, "s_", 2) ||
                strcmp(ent->d_name + len - 4, ".log")) continue;
            char path[128];
            snprintf(path, sizeof(path), "%s/%.63s", s_log.directory, ent->d_name);
            struct stat st;
            if (stat(path, &st) || !S_ISREG(st.st_mode)) continue;
            ++count;
            if (!oldest[0] || st.st_mtime < oldest_time) {
                strcpy(oldest, ent->d_name);
                oldest_time = st.st_mtime;
            }
        }
        closedir(dir);
        if (count < MAX_SESSIONS || !oldest[0]) return;
        char path[128];
        snprintf(path, sizeof(path), "%s/%s", s_log.directory, oldest);
        if (unlink(path)) return;
        strcpy(path + strlen(path) - 4, ".idx");
        unlink(path);
    }
}

esp_err_t log_system_enable_file_storage(const char *directory)
{
    if (!directory || directory[0] != '/' || strlen(directory) >= sizeof(s_log.directory))
        return ESP_ERR_INVALID_ARG;
    if (!s_log.mutex || !s_log.initialized) return ESP_ERR_INVALID_STATE;
    xSemaphoreTake(s_log.mutex, portMAX_DELAY);
    esp_err_t err = ESP_FAIL;
    if (s_log.directory[0]) { err = ESP_ERR_INVALID_STATE; goto done; }
    if (mkdir(directory, 0755) && errno != EEXIST) goto done;
    struct stat st;
    if (stat(directory, &st) || !S_ISDIR(st.st_mode)) goto done;
    strcpy(s_log.directory, directory);
    purge_old_sessions();
    time_t now = time(NULL);
    struct tm tm;
    localtime_r(&now, &tm);
    char stamp[24];
    strftime(stamp, sizeof(stamp), "s_%Y%m%d_%H%M%S", &tm);
    snprintf(s_log.session, sizeof(s_log.session), "%s_%08lx", stamp, (unsigned long)esp_random());
    char path[128];
    snprintf(path, sizeof(path), "%s/%s.log", s_log.directory, s_log.session);
    s_log.file = fopen(path, "w");
    if (!s_log.file) goto reset_path;
    s_log.file_bytes = 0;
    esp_timer_create_args_t args = { .callback = flush_timer_cb, .name = "log_flush" };
    err = esp_timer_create(&args, &s_log.timer);
    if (err == ESP_OK) err = esp_timer_start_periodic(s_log.timer, 5000000);
    if (err != ESP_OK) {
        if (s_log.timer) esp_timer_delete(s_log.timer);
        s_log.timer = NULL;
        fclose(s_log.file);
        s_log.file = NULL;
        goto reset_path;
    }
    flush_locked();
    goto done;
reset_path:
    s_log.directory[0] = 0;
done:
    xSemaphoreGive(s_log.mutex);
    if (err == ESP_OK) log_uploader_start();
    return err;
}

esp_err_t log_system_init(void)
{
    if (!s_log.mutex) s_log.mutex = xSemaphoreCreateMutex();
    if (!s_log.mutex) return ESP_ERR_NO_MEM;
    xSemaphoreTake(s_log.mutex, portMAX_DELAY);
    if (s_log.initialized) { xSemaphoreGive(s_log.mutex); return ESP_OK; }
    if (!s_log.ring) s_log.ring = heap_caps_calloc_prefer(RING_LINES, sizeof(log_line_t), 2,
        MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    if (!s_log.ring) { xSemaphoreGive(s_log.mutex); return ESP_ERR_NO_MEM; }
    memset(s_log.ring, 0, RING_LINES * sizeof(log_line_t));
    s_log.head = s_log.count = 0;
    s_log.directory[0] = 0;
    s_log.initialized = true;
    xSemaphoreGive(s_log.mutex);
    esp_err_t err = log_capture_init(); /* Creates default loop if needed. */
    if (err != ESP_OK) {
        xSemaphoreTake(s_log.mutex, portMAX_DELAY);
        s_log.initialized = false;
        xSemaphoreGive(s_log.mutex);
        return err;
    }
    log_uploader_pause(false);
    log_event("sys", "session_start", NULL);
    log_event("sys", "boot", NULL);
    if (CONFIG_TYPEFLOW_LOG_DIRECTORY[0] &&
        log_system_enable_file_storage(CONFIG_TYPEFLOW_LOG_DIRECTORY) != ESP_OK)
        ESP_LOGW(TAG, "Configured filesystem unavailable; retaining logs in RAM");
    return ESP_OK;
}

void log_system_shutdown(void)
{
    if (!s_log.mutex) return;
    log_event("sys", "session_end", NULL);
    log_uploader_pause(true);
    log_uploader_stop();
    if (s_log.timer) {
        esp_timer_stop(s_log.timer);
        esp_timer_delete(s_log.timer);
        s_log.timer = NULL;
    }
    xSemaphoreTake(s_log.mutex, portMAX_DELAY);
    s_log.initialized = false;
    flush_locked();
    if (s_log.file) { fclose(s_log.file); s_log.file = NULL; }
    xSemaphoreGive(s_log.mutex);
    /* Keep ring/mutex alive for diagnostics and in-flight event callbacks. */
}

void log_event(const char *category, const char *event, const char *data_json)
{
    if (!category || !event || !s_log.mutex) return;
    cJSON *root = cJSON_CreateObject();
    cJSON *data = data_json ? cJSON_ParseWithOpts(data_json, NULL, true) : cJSON_CreateObject();
    if (!root) { cJSON_Delete(data); return; }
    if (!data) { data = cJSON_CreateObject(); event = "invalid_data"; }
    if (!cJSON_IsObject(data)) { cJSON_Delete(data); data = cJSON_CreateObject(); event = "invalid_data"; }
    struct timeval tv;
    gettimeofday(&tv, NULL);
    cJSON_AddNumberToObject(root, "t", (double)tv.tv_sec);
    cJSON_AddNumberToObject(root, "ms", tv.tv_usec / 1000);
    cJSON_AddNumberToObject(root, "uptime_ms", (double)(esp_timer_get_time() / 1000));
    cJSON_AddStringToObject(root, "c", category);
    cJSON_AddStringToObject(root, "e", event);
    cJSON_AddItemToObject(root, "d", data);
    char line[LINE_BYTES];
    if (!cJSON_PrintPreallocated(root, line, sizeof(line) - 2, false))
        strcpy(line, "{\"c\":\"error\",\"e\":\"record_too_large\",\"d\":{}}");
    cJSON_Delete(root);
    strcat(line, "\n");
    xSemaphoreTake(s_log.mutex, portMAX_DELAY);
    if (s_log.initialized) {
        /* Flush before overwriting pending events; dump still retains history. */
        if (s_log.ring[s_log.head].pending) flush_locked();
        log_line_t *entry = &s_log.ring[s_log.head];
        strcpy(entry->text, line);
        entry->pending = true;
        s_log.head = (s_log.head + 1) % RING_LINES;
        if (s_log.count < RING_LINES) ++s_log.count;
    }
    xSemaphoreGive(s_log.mutex);
}

void log_page_nav(const char *direction, const char *page_name)
{
    if (!direction || !page_name) return;
    cJSON *data = cJSON_CreateObject();
    if (!data) return;
    cJSON_AddStringToObject(data, "dir", direction);
    cJSON_AddStringToObject(data, "page", page_name);
    char *json = cJSON_PrintUnformatted(data);
    if (json) { log_event("ui", "page_nav", json); cJSON_free(json); }
    cJSON_Delete(data);
}

int log_system_dump(char *buf, int buf_len)
{
    if (!buf || buf_len <= 0) return 0;
    buf[0] = 0;
    if (!s_log.mutex) return 0;
    xSemaphoreTake(s_log.mutex, portMAX_DELAY);
    unsigned keep = 0;
    size_t bytes = 0;
    while (keep < s_log.count) {
        unsigned idx = (s_log.head + RING_LINES - keep - 1) % RING_LINES;
        size_t len = strlen(s_log.ring[idx].text);
        if (bytes + len >= (size_t)buf_len) break;
        bytes += len; ++keep;
    }
    size_t offset = 0;
    for (unsigned n = keep; n > 0; --n) {
        const char *line = s_log.ring[(s_log.head + RING_LINES - n) % RING_LINES].text;
        size_t len = strlen(line);
        memcpy(buf + offset, line, len); offset += len;
    }
    buf[offset] = 0;
    xSemaphoreGive(s_log.mutex);
    return (int)offset;
}

const char *log_system_get_directory(void) { return s_log.directory; }
bool log_system_session_is_active(const char *session)
{
    if (!s_log.mutex) return false;
    xSemaphoreTake(s_log.mutex, portMAX_DELAY);
    bool active = s_log.file && !strcmp(session, s_log.session);
    xSemaphoreGive(s_log.mutex);
    return active;
}
