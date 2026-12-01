/* Derived from NomadCast (MIT). Internal optional upload worker. */
#pragma once
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif
void log_uploader_start(void);
/* Joins the worker before storage teardown; call from the lifecycle owner. */
void log_uploader_stop(void);
void log_uploader_on_wifi_connected(void);
void log_uploader_on_wifi_disconnected(void);
void log_uploader_pause(bool paused);
#ifdef __cplusplus
}
#endif
