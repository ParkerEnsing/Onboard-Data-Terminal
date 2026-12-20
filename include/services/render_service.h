#ifndef RENDER_SERVICE_H
#define RENDER_SERVICE_H

#include <lvgl.h>

namespace RenderService {
    uint32_t lvgl_tick_cb(void);
    void lvgl_flush_cb(lv_display_t* disp, const lv_area_t* area, uint8_t* px_buf);
    void lvgl_rounder_cb(lv_event_t* event);
    void begin(void);
    void refresh(void);
    void full_refresh(void);
    void partial_refresh(void);
}

#endif