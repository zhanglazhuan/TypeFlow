cmake_minimum_required(VERSION 3.16)

# This debug project is independent of the ESP32-S3 application.
set(IDF_TARGET "esp32p4")
set(EXTRA_COMPONENT_DIRS
    "${CMAKE_CURRENT_LIST_DIR}/../../drivers/jd9365"
    "${CMAKE_CURRENT_LIST_DIR}/../../system/controller"
    "${CMAKE_CURRENT_LIST_DIR}/../../system/uilv"
    "${CMAKE_CURRENT_LIST_DIR}/../../system/events"
    "${CMAKE_CURRENT_LIST_DIR}/../../system/logs"
)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(t_display)
