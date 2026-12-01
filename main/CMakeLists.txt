# main/CMakeLists.txt
idf_component_register(
    SRCS "TypeFlow.c"
    INCLUDE_DIRS "."
    REQUIRES logs events monitor ota target storage controller uilv hidout input candbar
             settings app_manager launcher settings_app
)
