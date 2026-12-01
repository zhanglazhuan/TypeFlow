idf_component_register(SRCS "t_display.c" "display_lvgl.c"
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES controller esp_psram uilv)
