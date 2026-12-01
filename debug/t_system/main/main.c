/* No GPIO/peripheral setup, network access, flashing or restart in this test. */
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "log_system.h"
#include "monitor.h"
#include "ota.h"
#include "ota_version.h"
#include "app_event.h"
#include "cJSON.h"
#include "esp_log.h"

static void no_url_cb(ota_check_result_t result, const char *ver, const char *change,
                     const char *url, const char *date, void *ctx)
{
    (void)ver; (void)change; (void)url; (void)date;
    assert(result == OTA_CHECK_ERROR_NO_URL);
    ++*(int *)ctx;
}

void app_main(void)
{
    ESP_ERROR_CHECK(log_system_init());
    ESP_ERROR_CHECK(log_system_init());
    ESP_ERROR_CHECK(monitor_init());
    ESP_ERROR_CHECK(monitor_init());
    ESP_ERROR_CHECK(ota_init());
    assert(!ota_is_supported()); /* This test deliberately uses factory only. */
    int calls = 0;
    if (!OTA_DEFAULT_MANIFEST_URL[0]) {
        ota_check(NULL, no_url_cb, &calls);
        assert(calls == 1);
    }
    assert(ota_version_compare("1.10.0", "1.9.9") > 0);
    assert(ota_version_compare("1.0.0-rc.2", "1.0.0") < 0);
    log_page_nav("push", "test\"page");
    app_event_battery_t battery = { .percent = 73, .charging = true };
    ESP_ERROR_CHECK(app_event_post(APP_EVT_BATTERY_CHANGED, &battery, sizeof(battery)));
    vTaskDelay(pdMS_TO_TICKS(100));
    char *dump = malloc(32768);
    assert(dump);
    int bytes = log_system_dump(dump, 32768);
    assert(bytes > 0 && strstr(dump, "battery") && strstr(dump, "page_nav"));
    char *save;
    for (char *line = strtok_r(dump, "\n", &save); line; line = strtok_r(NULL, "\n", &save)) {
        cJSON *json = cJSON_Parse(line);
        assert(cJSON_IsObject(json));
        cJSON_Delete(json);
    }
    free(dump);
    monitor_report();
    log_system_shutdown();
    ESP_ERROR_CHECK(log_system_init());
    ESP_LOGI("t_system", "PASS: init, RAM logs, events, versions, factory-only OTA guard");
}
