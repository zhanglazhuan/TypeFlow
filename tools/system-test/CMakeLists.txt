cmake_minimum_required(VERSION 3.16)
project(typeflow_ota_checks C)
get_filename_component(TYPEFLOW_ROOT "../.." ABSOLUTE BASE_DIR "${CMAKE_CURRENT_LIST_DIR}")
set(ESP_IDF_DIR "$ENV{IDF_PATH}" CACHE PATH "ESP-IDF source, used only for cJSON")
if(NOT EXISTS "${ESP_IDF_DIR}/components/json/cJSON/cJSON.c")
    message(FATAL_ERROR "Set ESP_IDF_DIR to the ESP-IDF source directory")
endif()
# Small generated include shims keep all platform doubles in mock.h/mock.c.
set(MOCK_DIR "${CMAKE_CURRENT_BINARY_DIR}/mock")
foreach(header sdkconfig.h esp_err.h esp_log.h esp_https_ota.h esp_ota_ops.h
               esp_app_desc.h esp_crt_bundle.h esp_http_client.h esp_system.h
               esp_timer.h esp_heap_caps.h esp_random.h esp_event.h
               freertos/FreeRTOS.h freertos/task.h freertos/semphr.h)
    get_filename_component(parent "${MOCK_DIR}/${header}" DIRECTORY)
    file(MAKE_DIRECTORY "${parent}")
    file(WRITE "${MOCK_DIR}/${header}" "#include \"mock.h\"\n")
endforeach()
add_executable(ota_checks main.c mock.c
    "${TYPEFLOW_ROOT}/system/ota/ota.c"
    "${TYPEFLOW_ROOT}/system/ota/ota_version.c"
    "${ESP_IDF_DIR}/components/json/cJSON/cJSON.c")
target_include_directories(ota_checks PRIVATE . "${MOCK_DIR}"
    "${TYPEFLOW_ROOT}/system/ota" "${ESP_IDF_DIR}/components/json/cJSON")
target_compile_features(ota_checks PRIVATE c_std_11)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(ota_checks PRIVATE -Wall -Wextra -Wno-unused-parameter -UNDEBUG)
endif()
enable_testing()
add_test(NAME ota_error_recovery COMMAND ota_checks)
add_executable(logs_checks logs_main.c mock.c
    "${TYPEFLOW_ROOT}/system/logs/log_system.c"
    "${TYPEFLOW_ROOT}/system/logs/log_capture.c"
    "${ESP_IDF_DIR}/components/json/cJSON/cJSON.c")
target_include_directories(logs_checks PRIVATE . "${MOCK_DIR}"
    "${TYPEFLOW_ROOT}/system/logs" "${TYPEFLOW_ROOT}/system/events"
    "${ESP_IDF_DIR}/components/json/cJSON")
target_compile_features(logs_checks PRIVATE c_std_11)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(logs_checks PRIVATE -Wall -Wextra -Wno-unused-parameter -UNDEBUG)
endif()
add_test(NAME logs_ring_and_events COMMAND logs_checks)
