#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Initialize LVGL on the calling task after display_control_init().
 * The calling task becomes the UI owner. It must repeatedly call uilv_process()
 * and perform all widget/navigation/LVGL calls on that same task.
 * This component does not create an additional LVGL task.
 */
esp_err_t uilv_init(void);
lv_display_t *uilv_get_display(void);
bool uilv_is_owner_task(void);

/** Process queued UI callbacks and LVGL timers; return suggested sleep in ms.
 * Only call from the UI owner. Returns 20 before init/on another task.
 */
uint32_t uilv_process(void);

/** Queue work from any task without calling LVGL from a worker/event handler.
 * On success data must remain valid until callback(data) runs on the UI owner;
 * the callback owns disposal. On failure the caller retains ownership.
 * A full 16-entry queue returns ESP_ERR_TIMEOUT immediately.
 */
esp_err_t uilv_call_async(void (*callback)(void *data), void *data);

/** Set the shared CJK font with Montserrat fallback for LV_SYMBOL_* glyphs.
 * Call on the UI owner after init; font must remain valid for the UI lifetime.
 * NULL selects Montserrat 14. Existing object styles must be updated by caller.
 */
void uilv_set_cjk_font(const lv_font_t *font);
extern const lv_font_t *g_cjk_font; // NomadCast widget compatibility

#ifdef __cplusplus
}
#endif
