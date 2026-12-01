/*
 * display_control — 屏幕门面
 *
 * 上层通过这里初始化、绘图、调背光，无需接触板级 GPIO 或 DSI/SPI。
 * P4 使用 HD69001C40 / JD9365，S3 保留 ST7789 后端。
 */

#ifndef DISPLAY_CONTROL_H
#define DISPLAY_CONTROL_H

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint16_t h_res;             /**< 传输画面宽度，P4 默认 600 */
    uint16_t v_res;
    uint16_t visible_h_res;     /**< 可见玻璃宽度，P4 为 280；裁切偏移未校准 */
    uint16_t visible_x_offset;  /**< 可见窗口在原生 DSI 光栅中的起始列 */
    uint8_t bits_per_pixel;     /**< P4 RGB888=24；S3 RGB565=16 */
    bool draw_is_synchronous;   /**< true 时 draw_bitmap 返回后可复用源缓冲 */
} display_control_info_t;

/** @brief 初始化面板、电源、总线和背光；重复调用成功后无副作用。 */
esp_err_t display_control_init(void);

/** @brief 获取当前后端的固定参数；初始化前也可查询。 */
const display_control_info_t *display_control_get_info(void);

/** @brief 取面板 handle，供 uilv 绑定 LVGL flush 回调。 */
esp_lcd_panel_handle_t display_control_get_panel(void);

/** @brief 取传输 IO，供 S3 SPI 异步 flush 绑定完成回调；未初始化返回 NULL。 */
esp_lcd_panel_io_handle_t display_control_get_io(void);

/** @brief 背光开关。P4 开启时恢复上次非零亮度，默认 50%。 */
esp_err_t display_control_set_backlight(bool on);

/** @brief 背光亮度 0~100。P4 使用 PWM；S3 暂退化为开/关。 */
esp_err_t display_control_set_brightness(uint8_t percent);

/** @brief 绘制紧密排列的矩形像素，x_end/y_end 不包含在区域内。
 * 像素格式和源缓冲的复用时机见 get_info()。P4 RGB888 内存顺序为 B/G/R。
 * 本接口不加锁；调用方负责串行绘图。通过 get_panel() 注册异步完成回调。
 */
esp_err_t display_control_draw_bitmap(int x_start, int y_start, int x_end, int y_end,
                                      const void *pixels);

/** @brief 获取 P4 驱动的完整帧缓冲，写入后调用 draw_bitmap 刷新缓存。
 * S3 返回 ESP_ERR_NOT_SUPPORTED。调用方不得释放该内存。
 */
esp_err_t display_control_get_frame_buffer(void **frame_buffer);

#ifdef __cplusplus
}
#endif

#endif /* DISPLAY_CONTROL_H */
