#pragma once

#include "driver/gpio.h"
#include "driver/ledc.h"
#include "sdkconfig.h"

/* Adapter H1: 1=RESET_GPIO, 2=STBYB_GPIO, 3=BL_EN, 4=GND.
 * DSI differential signals use dedicated P4 pads, not the GPIO matrix.
 */
#define BSP_LCD_PIN_RST             GPIO_NUM_36
#define BSP_LCD_PIN_STBYB           GPIO_NUM_38
#define BSP_LCD_PIN_BL              GPIO_NUM_40
#define BSP_LCD_DSI_LANES           2
#define BSP_LCD_LANE_MBPS           CONFIG_DISPLAY_HD69001_LANE_MBPS
#define BSP_LCD_H_RES               CONFIG_DISPLAY_HD69001_H_RES
#define BSP_LCD_V_RES               1424
#define BSP_LCD_VISIBLE_H_RES       280
#define BSP_LCD_HSYNC               24
#define BSP_LCD_HBP                 36
#define BSP_LCD_HFP                 20
#define BSP_LCD_VSYNC               2
#define BSP_LCD_VBP                 9
#define BSP_LCD_VFP                 32
#define BSP_LCD_PCLK_MHZ            CONFIG_DISPLAY_HD69001_PCLK_MHZ
#define BSP_LCD_PHY_MV              2500
#define BSP_LCD_PWM_TIMER           LEDC_TIMER_0
#define BSP_LCD_PWM_CHANNEL         LEDC_CHANNEL_0
#define BSP_LCD_PWM_RESOLUTION      LEDC_TIMER_10_BIT
#define BSP_LCD_PWM_MAX_DUTY        1023U
#define BSP_LCD_PWM_HZ              20000
