idf_component_register(SRCS "launcher.c" "launcher_home_ui.c" INCLUDE_DIRS "."
    REQUIRES lvgl esp_common app_manager input PRIV_REQUIRES uilv esp_app_format)
