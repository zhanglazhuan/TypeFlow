/* Derived from NomadCast (MIT). */
#pragma once
#include "esp_err.h"
#include "sdkconfig.h"
#ifdef __cplusplus
extern "C" {
#endif
#define MONITOR_SAMPLE_INTERVAL_SEC CONFIG_TYPEFLOW_MONITOR_INTERVAL_SEC
#define MONITOR_DRAM_USED_PCT_THRESHOLD CONFIG_TYPEFLOW_MONITOR_DRAM_PCT
#define MONITOR_PSRAM_USED_PCT_THRESHOLD CONFIG_TYPEFLOW_MONITOR_PSRAM_PCT
#define MONITOR_DRAM_MIN_FREE_THRESHOLD CONFIG_TYPEFLOW_MONITOR_MIN_INTERNAL
#define MONITOR_ALERT_DURATION_SEC CONFIG_TYPEFLOW_MONITOR_ALERT_SEC
/* Idempotent; propagates timer creation/start failure. */
esp_err_t monitor_init(void);
/* Callable from a task; prints heap and optional task stack watermarks. */
void monitor_report(void);
#ifdef __cplusplus
}
#endif
