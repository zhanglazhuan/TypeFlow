cmake_minimum_required(VERSION 3.16)
set(SUPPORTED_TARGETS esp32p4)
set(IDF_TARGET "esp32p4")
set(COMPONENTS main)
get_filename_component(TYPEFLOW_ROOT "../.." ABSOLUTE)
set(EXTRA_COMPONENT_DIRS
    "${TYPEFLOW_ROOT}/system/logs"
    "${TYPEFLOW_ROOT}/system/monitor"
    "${TYPEFLOW_ROOT}/system/ota"
    "${TYPEFLOW_ROOT}/system/events")
file(STRINGS "${TYPEFLOW_ROOT}/version.txt" PROJECT_VER LIMIT_COUNT 1)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(t_system)
