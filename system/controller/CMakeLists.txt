# system/controller/CMakeLists.txt
# 硬件门面层：上层不直接碰 drivers/，一律经过这里。
if(IDF_TARGET STREQUAL "esp32p4")
    # The validated P4 DSI backend owns its power, reset and backlight.
    idf_component_register(
        SRCS "display_control.c" "display_control_common.c"
        INCLUDE_DIRS "."
        PRIV_INCLUDE_DIRS "../../boards/esp32p4"
        REQUIRES esp_lcd
        PRIV_REQUIRES jd9365 esp_driver_gpio esp_driver_ledc esp_hw_support esp_psram
    )
else()
    idf_component_register(
        SRCS "display_control_st7789.c" "display_control_common.c"
        INCLUDE_DIRS "." "../../boards/esp32s3"
        REQUIRES esp_driver_spi esp_driver_gpio esp_lcd
    )
endif()
