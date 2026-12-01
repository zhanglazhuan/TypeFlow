/* Derived from NomadCast (MIT); TypeFlow default esp_event loop. */
#include "log_system.h"
#include "log_uploader.h"
#include "app_event.h"
#include <stdio.h>

static void on_app_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg; (void)base;
    switch ((app_event_id_t)id) {
    case APP_EVT_WIFI_CHANGED:
        if (data) {
            bool connected = ((const app_event_wifi_t *)data)->connected;
            log_event("net", connected ? "wifi_connected" : "wifi_disconnected", NULL);
            if (connected) log_uploader_on_wifi_connected();
            else log_uploader_on_wifi_disconnected();
        }
        break;
    case APP_EVT_BATTERY_CHANGED:
        if (data) {
            const app_event_battery_t *b = data;
            char buf[64];
            snprintf(buf, sizeof(buf), "{\"pct\":%d,\"chg\":%s}",
                     b->percent, b->charging ? "true" : "false");
            log_event("sys", "battery", buf);
        }
        break;
    case APP_EVT_BATTERY_LOW: log_event("sys", "battery_low", NULL); break;
    case APP_EVT_LINK_CHANGED: log_event("net", "link_changed", NULL); break;
    default: break; /* No raw input text, keystrokes, candidates or clock ticks. */
    }
}

esp_err_t log_capture_init(void)
{
    static bool registered;
    if (registered) return ESP_OK;
    esp_err_t err = app_event_init();
    if (err != ESP_OK) return err;
    err = esp_event_handler_register(APP_EVENT, ESP_EVENT_ANY_ID, on_app_event, NULL);
    if (err == ESP_OK) registered = true;
    return err;
}
