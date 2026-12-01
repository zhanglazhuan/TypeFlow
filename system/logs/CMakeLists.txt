idf_component_register(SRCS "log_system.c" "log_capture.c" "log_uploader.c"
    INCLUDE_DIRS "." REQUIRES esp_common
    PRIV_REQUIRES events esp_event esp_http_client mbedtls esp_timer heap json esp_hw_support)
