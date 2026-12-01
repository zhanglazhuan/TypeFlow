#pragma once
#include "view.h"
void settings_controller_attach(SettingsModel *model, SettingsView *view);
void settings_controller_detach(void);
void settings_controller_select(lv_event_t *event);
void settings_controller_preview(lv_event_t *event);
void settings_controller_save(lv_event_t *event);
void settings_controller_home(lv_event_t *event);
bool settings_controller_back(void);
