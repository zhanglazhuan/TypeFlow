#pragma once
#include "lvgl.h"
#include "model.h"
typedef enum { SETTINGS_DISPLAY, SETTINGS_STORAGE, SETTINGS_UPDATE, SETTINGS_ABOUT, SETTINGS_PAGE_COUNT } settings_page_t;
typedef struct {
    lv_obj_t *root, *content, *tabs[SETTINGS_PAGE_COUNT], *slider, *value, *save_status;
    settings_page_t page;
} SettingsView;
void settings_view_create(SettingsView *view, const SettingsModel *model, lv_obj_t *root);
void settings_view_select(SettingsView *view, const SettingsModel *model, settings_page_t page);
void settings_view_set_brightness(SettingsView *view, uint8_t value, const char *message);
