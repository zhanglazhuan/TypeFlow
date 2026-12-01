#include "display_control.h"
#include "sdkconfig.h"
#if CONFIG_IDF_TARGET_ESP32P4
#include "esp_lcd_mipi_dsi.h"
#endif

esp_err_t display_control_draw_bitmap(int x_start, int y_start, int x_end, int y_end,
                                      const void *pixels)
{
    esp_lcd_panel_handle_t panel = display_control_get_panel();
    if (!panel) return ESP_ERR_INVALID_STATE;
    const display_control_info_t *info = display_control_get_info();
    if (!pixels || x_start < 0 || y_start < 0 || x_end <= x_start || y_end <= y_start ||
        x_end > info->h_res || y_end > info->v_res) return ESP_ERR_INVALID_ARG;
    return esp_lcd_panel_draw_bitmap(panel, x_start, y_start, x_end, y_end, pixels);
}

esp_err_t display_control_get_frame_buffer(void **frame_buffer)
{
    if (!frame_buffer) return ESP_ERR_INVALID_ARG;
    *frame_buffer = NULL;
#if CONFIG_IDF_TARGET_ESP32P4
    esp_lcd_panel_handle_t panel = display_control_get_panel();
    if (!panel) return ESP_ERR_INVALID_STATE;
    return esp_lcd_dpi_panel_get_frame_buffer(panel, 1, frame_buffer);
#else
    return ESP_ERR_NOT_SUPPORTED;
#endif
}
