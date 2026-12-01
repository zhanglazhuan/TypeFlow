/* ESP32-P4 / HD69001C40: board power, reset, DSI/DPI and PWM ownership. */
#include "display_control.h"
#include "typeflow_hd69001.h"
#include "jd9365.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_check.h"
#include "esp_lcd_mipi_dsi.h"
#include "esp_ldo_regulator.h"
#include "esp_psram.h"

static const char *TAG = "disp_ctl";
static esp_lcd_dsi_bus_handle_t s_bus;
static esp_lcd_panel_io_handle_t s_io;
static esp_lcd_panel_handle_t s_panel;
#if CONFIG_DISPLAY_HD69001_PHY_INTERNAL_LDO
static esp_ldo_channel_handle_t s_phy_ldo;
#endif
static bool s_ready;
static bool s_pwm_ready;
static uint8_t s_brightness = CONFIG_DISPLAY_HD69001_BACKLIGHT_PERCENT;

const display_control_info_t *display_control_get_info(void)
{
    static const display_control_info_t info = {
        .h_res = BSP_LCD_H_RES,
        .v_res = BSP_LCD_V_RES,
        .visible_h_res = BSP_LCD_VISIBLE_H_RES,
        .visible_x_offset = CONFIG_DISPLAY_HD69001_X_OFFSET,
        .bits_per_pixel = 24,
        .draw_is_synchronous = true, // DPI CPU copy; DMA2D remains disabled
    };
    return &info;
}

static void delay_ms(unsigned ms)
{
    vTaskDelay(pdMS_TO_TICKS(ms));
}

static esp_err_t board_init(void)
{
    // Preload latches before enabling outputs. BL_EN's R2 pull-up may still
    // turn the backlight on before firmware starts or while downloading.
    ESP_RETURN_ON_ERROR(gpio_set_level(BSP_LCD_PIN_BL, 0), TAG, "BL latch failed");
    ESP_RETURN_ON_ERROR(gpio_set_level(BSP_LCD_PIN_RST, 0), TAG, "RESET latch failed");
    ESP_RETURN_ON_ERROR(gpio_set_level(BSP_LCD_PIN_STBYB, 0), TAG, "STBYB latch failed");
    const gpio_config_t outputs = {
        .pin_bit_mask = (1ULL << BSP_LCD_PIN_RST) | (1ULL << BSP_LCD_PIN_STBYB) |
                        (1ULL << BSP_LCD_PIN_BL),
        .mode = GPIO_MODE_OUTPUT,
    };
    ESP_RETURN_ON_ERROR(gpio_config(&outputs), TAG, "GPIO config failed");
    const ledc_timer_config_t timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = BSP_LCD_PWM_RESOLUTION,
        .timer_num = BSP_LCD_PWM_TIMER,
        .freq_hz = BSP_LCD_PWM_HZ,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ESP_RETURN_ON_ERROR(ledc_timer_config(&timer), TAG, "PWM timer failed");
    const ledc_channel_config_t channel = {
        .gpio_num = BSP_LCD_PIN_BL,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = BSP_LCD_PWM_CHANNEL,
        .timer_sel = BSP_LCD_PWM_TIMER,
        .duty = 0,
    };
    ESP_RETURN_ON_ERROR(ledc_channel_config(&channel), TAG, "PWM channel failed");
    s_pwm_ready = true;
#if CONFIG_DISPLAY_HD69001_PHY_INTERNAL_LDO
    const esp_ldo_channel_config_t phy = {
        .chan_id = CONFIG_DISPLAY_HD69001_PHY_LDO_CHANNEL,
        .voltage_mv = BSP_LCD_PHY_MV,
    };
    ESP_RETURN_ON_ERROR(esp_ldo_acquire_channel(&phy, &s_phy_ldo), TAG, "DPHY power failed");
    ESP_LOGI(TAG, "DPHY: internal LDO%d, %d mV",
             CONFIG_DISPLAY_HD69001_PHY_LDO_CHANNEL, BSP_LCD_PHY_MV);
#else
    ESP_LOGI(TAG, "DPHY: external 2.5 V supply");
#endif
    delay_ms(10);
    return ESP_OK;
}

static esp_err_t panel_reset(void)
{
    // DSI LP-11 is established before releasing reset; STBYB is active low.
    ESP_RETURN_ON_ERROR(gpio_set_level(BSP_LCD_PIN_STBYB, 1), TAG, "STBYB failed");
    ESP_RETURN_ON_ERROR(gpio_set_level(BSP_LCD_PIN_RST, 1), TAG, "RESET high failed");
    delay_ms(5);
    ESP_RETURN_ON_ERROR(gpio_set_level(BSP_LCD_PIN_RST, 0), TAG, "RESET low failed");
    delay_ms(10);
    ESP_RETURN_ON_ERROR(gpio_set_level(BSP_LCD_PIN_RST, 1), TAG, "RESET release failed");
    delay_ms(130);
    return ESP_OK;
}

static void init_cleanup(void)
{
    s_ready = false;
    if (s_pwm_ready) {
        (void)ledc_stop(LEDC_LOW_SPEED_MODE, BSP_LCD_PWM_CHANNEL, 0);
        s_pwm_ready = false;
    }
    (void)gpio_set_level(BSP_LCD_PIN_RST, 0);
    (void)gpio_set_level(BSP_LCD_PIN_STBYB, 0);
    if (s_panel) {
        (void)esp_lcd_panel_del(s_panel);
        s_panel = NULL;
    }
    if (s_io) {
        (void)esp_lcd_panel_io_del(s_io);
        s_io = NULL;
    }
    if (s_bus) {
        (void)esp_lcd_del_dsi_bus(s_bus);
        s_bus = NULL;
    }
#if CONFIG_DISPLAY_HD69001_PHY_INTERNAL_LDO
    if (s_phy_ldo) {
        (void)esp_ldo_release_channel(s_phy_ldo);
        s_phy_ldo = NULL;
    }
#endif
}

esp_err_t display_control_init(void)
{
    if (s_ready) return ESP_OK;
    esp_err_t ret = ESP_OK;
    ESP_GOTO_ON_ERROR(board_init(), fail, TAG, "board initialization failed");
    ESP_GOTO_ON_FALSE(esp_psram_is_initialized(), ESP_ERR_INVALID_STATE, fail, TAG,
                      "PSRAM is required for the DPI frame buffer");
    ESP_GOTO_ON_FALSE(CONFIG_DISPLAY_HD69001_X_OFFSET + BSP_LCD_VISIBLE_H_RES <= BSP_LCD_H_RES,
                      ESP_ERR_INVALID_ARG, fail, TAG, "visible window exceeds DSI raster");
    ESP_GOTO_ON_FALSE(BSP_LCD_LANE_MBPS * BSP_LCD_DSI_LANES >= BSP_LCD_PCLK_MHZ * 24,
                      ESP_ERR_INVALID_ARG, fail, TAG, "insufficient RGB888 lane bandwidth");

    const esp_lcd_dsi_bus_config_t bus_config = {
        .bus_id = 0,
        .num_data_lanes = BSP_LCD_DSI_LANES,
        .lane_bit_rate_mbps = BSP_LCD_LANE_MBPS,
    };
    ESP_GOTO_ON_ERROR(esp_lcd_new_dsi_bus(&bus_config, &s_bus), fail, TAG, "DSI bus failed");
    const esp_lcd_dbi_io_config_t dbi_config = {
        .virtual_channel = 0,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
    };
    ESP_GOTO_ON_ERROR(esp_lcd_new_panel_io_dbi(s_bus, &dbi_config, &s_io), fail, TAG, "DBI IO failed");
    const esp_lcd_dpi_panel_config_t dpi_config = {
        .virtual_channel = 0,
        .dpi_clk_src = MIPI_DSI_DPI_CLK_SRC_DEFAULT,
        .dpi_clock_freq_mhz = BSP_LCD_PCLK_MHZ,
        .in_color_format = LCD_COLOR_FMT_RGB888,
        .out_color_format = LCD_COLOR_FMT_RGB888,
        .num_fbs = 1,
        .video_timing = {
            .h_size = BSP_LCD_H_RES,
            .v_size = BSP_LCD_V_RES,
            .hsync_pulse_width = BSP_LCD_HSYNC,
            .hsync_back_porch = BSP_LCD_HBP,
            .hsync_front_porch = BSP_LCD_HFP,
            .vsync_pulse_width = BSP_LCD_VSYNC,
            .vsync_back_porch = BSP_LCD_VBP,
            .vsync_front_porch = BSP_LCD_VFP,
        },
    };
    ESP_GOTO_ON_ERROR(esp_lcd_new_panel_dpi(s_bus, &dpi_config, &s_panel), fail, TAG, "DPI panel failed");
    ESP_GOTO_ON_ERROR(panel_reset(), fail, TAG, "panel reset failed");
    ESP_GOTO_ON_ERROR(jd9365_init_hd69001(s_io), fail, TAG, "panel registers failed");
    // IDF has already allocated and cache-synced a black PSRAM frame buffer.
    ESP_GOTO_ON_ERROR(esp_lcd_panel_init(s_panel), fail, TAG, "video start failed");
    delay_ms(50);
    s_ready = true;
    ESP_GOTO_ON_ERROR(display_control_set_brightness(s_brightness), fail, TAG, "backlight failed");
    ESP_LOGI(TAG, "HD69001C40 ready: %dx%d (visible width %d), RGB888, %d lanes at %d Mbps",
             BSP_LCD_H_RES, BSP_LCD_V_RES, BSP_LCD_VISIBLE_H_RES,
             BSP_LCD_DSI_LANES, BSP_LCD_LANE_MBPS);
    return ESP_OK;
fail:
    init_cleanup();
    return ret;
}

esp_lcd_panel_handle_t display_control_get_panel(void)
{
    return s_ready ? s_panel : NULL;
}

esp_lcd_panel_io_handle_t display_control_get_io(void)
{
    return s_ready ? s_io : NULL;
}

esp_err_t display_control_set_brightness(uint8_t percent)
{
    if (percent > 100) return ESP_ERR_INVALID_ARG;
    if (!s_ready) return ESP_ERR_INVALID_STATE;
    ESP_RETURN_ON_ERROR(ledc_set_duty(LEDC_LOW_SPEED_MODE, BSP_LCD_PWM_CHANNEL,
                                     BSP_LCD_PWM_MAX_DUTY * percent / 100), TAG, "PWM duty failed");
    ESP_RETURN_ON_ERROR(ledc_update_duty(LEDC_LOW_SPEED_MODE, BSP_LCD_PWM_CHANNEL), TAG, "PWM update failed");
    if (percent > 0) s_brightness = percent;
    return ESP_OK;
}

esp_err_t display_control_set_backlight(bool on)
{
    return display_control_set_brightness(on ? s_brightness : 0);
}
