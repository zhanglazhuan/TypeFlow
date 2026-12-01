idf_component_register(SRCS "ota.c" "ota_version.c" INCLUDE_DIRS "."
    REQUIRES esp_common
    PRIV_REQUIRES esp_https_ota esp_http_client json app_update esp_app_format
                  esp_system esp_partition freertos mbedtls)
