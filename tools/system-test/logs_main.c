#include "mock.h"
#include "log_system.h"
#include "app_event.h"
#include "cJSON.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

static char s_dump[32768];
static int validate_lines(void)
{
    assert(log_system_dump(s_dump, sizeof(s_dump)) == (int)strlen(s_dump));
    int count = 0;
    for (char *p = s_dump; *p;) {
        char *end = strchr(p, '\n');
        assert(end);
        *end = 0;
        cJSON *json = cJSON_ParseWithOpts(p, NULL, true);
        assert(cJSON_IsObject(json));
        cJSON_Delete(json);
        p = end + 1; ++count;
    }
    return count;
}

int main(void)
{
    char one[1] = { 'x' };
    assert(!log_system_dump(one, 1) && !one[0]);
    assert(log_system_init() == ESP_OK);
    assert(log_system_init() == ESP_OK && mock_registrations == 1);
    assert(log_system_enable_file_storage("relative") == ESP_ERR_INVALID_ARG);
    log_page_nav("push", "page\"\\test");
    log_event("cat\"test", "event\\test", "{\"value\":42}");
    log_event("sys", "bad_json", "{");
    log_event("sys", "not_object", "[]");
    char huge[600]; memset(huge, 'x', sizeof(huge)-1); huge[599] = 0;
    log_event(huge, "oversized", NULL);
    assert(log_system_dump(s_dump, sizeof(s_dump)) > 0);
    assert(strstr(s_dump, "invalid_data") && strstr(s_dump, "record_too_large"));
    assert(validate_lines() == 7);
    for (int i = 0; i < 100; ++i) {
        char data[32]; snprintf(data, sizeof(data), "{\"seq\":%d}", i);
        log_event("metric", "sequence", data);
    }
    assert(validate_lines() == 64);
    assert(log_system_dump(s_dump, sizeof(s_dump)) > 0);
    assert(strstr(s_dump, "\"seq\":36") && !strstr(s_dump, "\"seq\":35"));
    assert(strstr(s_dump, "\"seq\":99"));
    char tiny[16];
    assert(!log_system_dump(tiny, sizeof(tiny)) && !tiny[0]);
    char latest[200];
    assert(log_system_dump(latest, sizeof(latest)) > 0);
    assert(strstr(latest, "\"seq\":99"));
    assert(latest[strlen(latest)-1] == '\n');
    app_event_battery_t battery = { .percent = 73, .charging = true };
    mock_dispatch_event(APP_EVT_BATTERY_CHANGED, &battery);
    app_event_wifi_t wifi = { .connected = true };
    mock_dispatch_event(APP_EVT_WIFI_CHANGED, &wifi);
    mock_dispatch_event(APP_EVT_TEXT_COMMITTED, "private-input");
    mock_dispatch_event(APP_EVT_KEY, NULL);
    assert(log_system_dump(s_dump, sizeof(s_dump)) > 0);
    assert(strstr(s_dump, "\"pct\":73") && strstr(s_dump, "wifi_connected"));
    assert(!strstr(s_dump, "private-input") && mock_wifi_connections == 1);
    log_system_shutdown();
    int bytes = log_system_dump(s_dump, sizeof(s_dump));
    assert(bytes > 0 && strstr(s_dump, "session_end"));
    log_event("sys", "after_shutdown", NULL);
    assert(log_system_dump(s_dump, sizeof(s_dump)) == bytes);
    assert(!strstr(s_dump, "after_shutdown"));
    assert(log_system_init() == ESP_OK && mock_registrations == 1);
    assert(validate_lines() == 2);
    log_system_shutdown();
    log_system_shutdown();
    puts("PASS: NDJSON, invalid/oversize records, ring wrap, dump boundaries, events, shutdown/reinit");
    return 0;
}
