idf_component_register(SRCS "app.c" "model.c" "view.c" "controller.c" "hal_esp.c"
    INCLUDE_DIRS "." REQUIRES lvgl app_manager esp_common
    PRIV_REQUIRES uilv settings controller ota app_update esp_app_format
                  esp_system esp_partition esp_timer heap spi_flash)
