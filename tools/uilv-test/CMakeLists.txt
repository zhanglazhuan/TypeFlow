cmake_minimum_required(VERSION 3.16)
project(uilv_native_checks C CXX)
get_filename_component(TYPEFLOW_ROOT "../.." ABSOLUTE BASE_DIR "${CMAKE_CURRENT_LIST_DIR}")
set(LVGL_ROOT "${TYPEFLOW_ROOT}/debug/t_display/managed_components/lvgl__lvgl" CACHE PATH "LVGL 9.5.0 source")
set(LV_BUILD_CONF_PATH "${CMAKE_CURRENT_LIST_DIR}/lv_conf.h" CACHE PATH "" FORCE)
set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_USE_THORVG_INTERNAL OFF CACHE BOOL "" FORCE)
add_subdirectory("${LVGL_ROOT}" lvgl)
file(GLOB_RECURSE UI_SOURCES
    "${TYPEFLOW_ROOT}/system/uilv/framework/*.c"
    "${TYPEFLOW_ROOT}/system/uilv/widgets/*.c"
    "${TYPEFLOW_ROOT}/system/uilv/theme/*.c"
    "${TYPEFLOW_ROOT}/system/uilv/utils/*.c"
    "${TYPEFLOW_ROOT}/system/uilv/fonts/*.c"
    "${TYPEFLOW_ROOT}/system/uilv/imgs/*.c")
add_executable(uilv_checks main.c ${UI_SOURCES} "${TYPEFLOW_ROOT}/system/uilv/pinyin_zh_cn.c")
target_include_directories(uilv_checks PRIVATE stubs
    "${TYPEFLOW_ROOT}/system/uilv" "${TYPEFLOW_ROOT}/system/uilv/framework"
    "${TYPEFLOW_ROOT}/system/uilv/widgets" "${TYPEFLOW_ROOT}/system/uilv/theme"
    "${TYPEFLOW_ROOT}/system/uilv/utils" "${TYPEFLOW_ROOT}/system/events"
    "${TYPEFLOW_ROOT}/system/logs")
target_link_libraries(uilv_checks PRIVATE lvgl)
enable_testing()
add_test(NAME uilv_widgets COMMAND uilv_checks)

# Launcher exercises the real uilv port, LVGL rotation/flush and app lifecycle.
set(PORT_MOCK_DIR "${CMAKE_CURRENT_BINARY_DIR}/port_mock")
foreach(header sdkconfig.h esp_heap_caps.h esp_psram.h esp_timer.h
               esp_lcd_panel_io.h esp_lcd_panel_ops.h esp_app_desc.h
               freertos/FreeRTOS.h freertos/task.h freertos/queue.h)
    get_filename_component(parent "${PORT_MOCK_DIR}/${header}" DIRECTORY)
    file(MAKE_DIRECTORY "${parent}")
    file(WRITE "${PORT_MOCK_DIR}/${header}" "#include \"ui_port.h\"\n")
endforeach()
add_executable(launcher_checks launcher_main.c ui_port.c
    "${TYPEFLOW_ROOT}/system/uilv/uilv.c"
    "${TYPEFLOW_ROOT}/system/uilv/theme/ls_theme.c"
    "${TYPEFLOW_ROOT}/system/uilv/fonts/font_deng.c"
    "${TYPEFLOW_ROOT}/system/uilv/imgs/60x60/ic_settings_60x60.c"
    "${TYPEFLOW_ROOT}/system/app_manager/app_manager.c"
    "${TYPEFLOW_ROOT}/system/launcher/launcher.c"
    "${TYPEFLOW_ROOT}/system/launcher/launcher_home_ui.c"
    "${TYPEFLOW_ROOT}/app/settings_app/app.c"
    "${TYPEFLOW_ROOT}/app/settings_app/model.c"
    "${TYPEFLOW_ROOT}/app/settings_app/view.c"
    "${TYPEFLOW_ROOT}/app/settings_app/controller.c")
target_include_directories(launcher_checks PRIVATE . stubs "${PORT_MOCK_DIR}"
    "${TYPEFLOW_ROOT}/system/uilv" "${TYPEFLOW_ROOT}/system/uilv/theme"
    "${TYPEFLOW_ROOT}/system/controller" "${TYPEFLOW_ROOT}/system/events"
    "${TYPEFLOW_ROOT}/system/app_manager" "${TYPEFLOW_ROOT}/system/launcher"
    "${TYPEFLOW_ROOT}/app/settings_app" "${TYPEFLOW_ROOT}/system/input")
target_link_libraries(launcher_checks PRIVATE lvgl)
enable_testing()
add_test(NAME launcher_lifecycle_and_rotation COMMAND launcher_checks)
foreach(check_target uilv_checks launcher_checks)
    if(MSVC)
        target_compile_options(${check_target} PRIVATE /UNDEBUG)
    else()
        target_compile_options(${check_target} PRIVATE -UNDEBUG)
    endif()
endforeach()
