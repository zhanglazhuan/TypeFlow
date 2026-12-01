#pragma once

#include "esp_err.h"
#include "esp_lcd_panel_io.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Configure the HD69001C40 profile: two DSI lanes, RGB888, sleep-out and
 * display-on. The caller owns IO, power, hardware reset and the DPI panel.
 * Call after reset has been released for 130 ms, before starting DPI video.
 * This supplier-specific profile must not be applied to other JD9365 panels.
 */
esp_err_t jd9365_init_hd69001(esp_lcd_panel_io_handle_t io);

#ifdef __cplusplus
}
#endif
