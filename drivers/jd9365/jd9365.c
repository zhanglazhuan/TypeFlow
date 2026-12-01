#include <stddef.h>
#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_check.h"
#include "jd9365.h"

typedef struct {
    uint8_t cmd;
    uint8_t data;
} panel_reg_t;

#include "hd69001_init.h"

static const char *TAG = "jd9365";

esp_err_t jd9365_init_hd69001(esp_lcd_panel_io_handle_t io)
{
    ESP_RETURN_ON_FALSE(io, ESP_ERR_INVALID_ARG, TAG, "null panel IO");
    for (size_t i = 0; i < sizeof(hd69001_init) / sizeof(hd69001_init[0]); ++i) {
        ESP_RETURN_ON_ERROR(esp_lcd_panel_io_tx_param(io, hd69001_init[i].cmd,
                                                    &hd69001_init[i].data, 1),
                            TAG, "init command 0x%02x failed", hd69001_init[i].cmd);
    }
    // The supplier table ends on page 0: DCS pixel format, not page 1's 3Ah.
    const uint8_t rgb888 = 0x77;
    ESP_RETURN_ON_ERROR(esp_lcd_panel_io_tx_param(io, 0x3A, &rgb888, 1), TAG, "RGB888 failed");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_io_tx_param(io, 0x11, NULL, 0), TAG, "sleep-out failed");
    vTaskDelay(pdMS_TO_TICKS(120));
    ESP_RETURN_ON_ERROR(esp_lcd_panel_io_tx_param(io, 0x29, NULL, 0), TAG, "display-on failed");
    vTaskDelay(pdMS_TO_TICKS(5));
    const uint8_t te = 0;
    return esp_lcd_panel_io_tx_param(io, 0x35, &te, 1);
}
