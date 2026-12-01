/* P4 product keyboard backend. Hardware transport/pins are not assigned yet.
 * Keep the semantic event contract; do not revive the removed AW9523 backend. */
#include "input.h"
#include "esp_log.h"

esp_err_t input_init(input_cb_t cb, void *ctx)
{
    (void)ctx;
    if (!cb) return ESP_ERR_INVALID_ARG;
    ESP_LOGW("input", "P4 keyboard acquisition backend is not configured");
    return ESP_ERR_NOT_SUPPORTED;
}
