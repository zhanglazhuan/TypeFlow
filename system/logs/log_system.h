/* NomadCast (MIT), adapted to TypeFlow: RAM first, optional mounted VFS. */
#pragma once
#include <stdbool.h>
#include "esp_err.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Lifecycle calls are serialized by the application owner task. No filesystem
 * or network is required. No ESP_LOG hook: this records structured events. */
esp_err_t log_system_init(void);
void log_system_shutdown(void);
/* Call after mounting storage. Only creates the final directory, never mounts
 * or formats a partition. Empty/relative/overlong paths are rejected. */
esp_err_t log_system_enable_file_storage(const char *directory);
/* Task-safe. Category/event strings are JSON escaped; data must be a JSON
 * object, NULL means {}. Invalid/oversize records become a valid error record. */
void log_event(const char *category, const char *event, const char *data_json);
void log_page_nav(const char *direction, const char *page_name);
/* Copies newest complete NDJSON lines in chronological order, NUL terminates,
 * returns bytes excluding NUL. Does not consume the ring. */
int log_system_dump(char *buf, int buf_len);
void log_system_flush(void);
/* Internal uploader helpers; path is stable until the next lifecycle init. */
const char *log_system_get_directory(void);
bool log_system_session_is_active(const char *session);
#ifdef __cplusplus
}
#endif
