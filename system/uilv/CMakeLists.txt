# Complete NomadCast UI library plus the TypeFlow display port.
# The source's nested CMakeLists are preserved; only this entry registers IDF.
# ESP-IDF also reads this in script mode; new source files need idf.py reconfigure.
file(GLOB_RECURSE UILV_SOURCES
    "framework/*.c" "widgets/*.c" "theme/*.c" "utils/*.c"
    "fonts/*.c" "imgs/*.c"
)
idf_component_register(
    SRCS "uilv.c" "pinyin_zh_cn.c" ${UILV_SOURCES}
    INCLUDE_DIRS "." "framework" "widgets" "theme" "utils" "fonts"
                 "imgs/16x16" "imgs/24x24" "imgs/40x40" "imgs/60x60"
    REQUIRES lvgl controller events
    PRIV_REQUIRES esp_timer esp_psram logs
)
