/* Derived from NomadCast (MIT); TypeFlow OTA service. */
#pragma once
#include <stdbool.h>
#include "esp_err.h"
#include "sdkconfig.h"
#define OTA_DEFAULT_MANIFEST_URL CONFIG_TYPEFLOW_OTA_MANIFEST_URL
#ifdef __cplusplus
extern "C" {
#endif
typedef enum {
    OTA_CHECK_UP_TO_DATE, OTA_CHECK_UPDATE_AVAILABLE,
    OTA_CHECK_ERROR_NETWORK, OTA_CHECK_ERROR_PARSE, OTA_CHECK_ERROR_NO_URL,
} ota_check_result_t;
/* Strings are borrowed for the callback duration. Callbacks run in the caller's
 * task (auto-update has its own task). Dispatch UI changes via uilv_call_async. */
typedef void (*ota_check_cb_t)(ota_check_result_t result,
    const char *new_version, const char *changelog, const char *firmware_url,
    const char *release_date, void *user_data);
typedef void (*ota_progress_cb_t)(int percent, void *user_data);
/* No network access; does not cancel rollback. */
esp_err_t ota_init(void);
bool ota_is_supported(void);
/* Call after application startup checks succeed. */
esp_err_t ota_confirm_running(void);
/* Blocking. NULL/empty URL uses default; callback fires exactly once. */
void ota_check(const char *manifest_url, ota_check_cb_t cb, void *user_data);
/* Explicit opt-in: checks, installs a newer image and reboots in a worker. */
void ota_auto_update_check(const char *manifest_url);
/* Blocking install to next OTA slot. Validates target/project, returns true on
 * success; caller chooses when to restart. Call outside the UI owner task. */
bool ota_perform(const char *firmware_url, ota_progress_cb_t cb, void *user_data);
#ifdef __cplusplus
}
#endif
