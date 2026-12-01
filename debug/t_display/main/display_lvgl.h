#pragma once

/* Start after display_control_init(); one task owns all LVGL calls. */
void display_lvgl_start(void);
