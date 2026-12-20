#include "services/render_service.h"
#include <Arduino.h>
#include "drivers/elecrow_epd_driver.h"


namespace {
    EPaperDisplay EPD;
    uint8_t epd_frame_buffer[EPD.Y * EPD.SOURCE_BYTES * 2] = {0x00};
    static uint8_t display_buffer[EPD.X * EPD.Y / 8 + 8]; // full buffer (1 byte per 8 px) + LVGL palette

    lv_display_t* _display;

    const uint8_t FAST_REFRESH_LIMIT = 20;
    uint8_t refresh_counter = 0;
}


constexpr uint16_t VISIBLE_LEFT_WIDTH_PX = EPD.X >> 1;
constexpr uint16_t SEAM_LVGL_BYTE_INDEX = VISIBLE_LEFT_WIDTH_PX >> 3;
constexpr uint16_t SEAM_LVGL_X_PX = SEAM_LVGL_BYTE_INDEX << 3;
constexpr uint16_t LEFT_EPD_SEAM_BYTE_INDEX = SEAM_LVGL_BYTE_INDEX;
constexpr uint16_t RIGHT_EPD_SEAM_BYTE_INDEX = SEAM_LVGL_BYTE_INDEX + 1;


uint32_t RenderService::lvgl_tick_cb(void) {
	return millis();
}


void RenderService::lvgl_flush_cb(lv_display_t* disp, const lv_area_t* area, uint8_t* px_buf) {
	px_buf += 8; // skip the unneeded color palette

	const uint32_t width_px = area->x2 - area->x1 + 1; // width of LVGL area in px
	const uint32_t height_px = area->y2 - area->y1 + 1; // height of LVGL area in px
	const uint32_t lvgl_bytes_per_row = width_px >> 3;

	for (uint32_t area_row = 0; area_row < height_px; area_row++) {
		const uint32_t epd_row_index = area->y1 + area_row;
		uint8_t* epd_row = &epd_frame_buffer[epd_row_index * EPD.SOURCE_BYTES * 2 + (area->x1 >> 3)];
		const uint8_t* lvgl_row = px_buf + area_row * lvgl_bytes_per_row;

		for (uint16_t area_byte = 0; area_byte < lvgl_bytes_per_row; area_byte++) {
			const uint16_t lvgl_index = area->x1 + area_byte * 8;
			const uint8_t byte_to_draw = lvgl_row[area_byte];

			if (lvgl_index < SEAM_LVGL_X_PX) {
				epd_row[lvgl_index >> 3] = byte_to_draw;
			}
			else if (lvgl_index == SEAM_LVGL_X_PX) {
				epd_row[LEFT_EPD_SEAM_BYTE_INDEX]  = (byte_to_draw & 0xF0) | 0x0F; // keep the left half of the byte and set the right half to white
				epd_row[RIGHT_EPD_SEAM_BYTE_INDEX] = 0xF0 | (byte_to_draw & 0x0F); // keep the right half of the byte and set the left half to white
			}
			else {
				epd_row[(lvgl_index >> 3) + 1] = byte_to_draw; // skip the seam
			}
		}
	}

	lv_display_flush_ready(disp);
}


void RenderService::lvgl_rounder_cb(lv_event_t* event) {
	lv_area_t* area = lv_event_get_invalidated_area(event);
	area->x1 &= ~0x7; // snaps x1 to the left side of the byte
	area->x2 |= 0x7; // snaps x2 to the right side of the byte
}


void RenderService::begin(void) {
    EPD.begin();

    lv_init();

	_display = lv_display_create(EPD.X, EPD.Y);

	lv_display_set_color_format(_display, LV_COLOR_FORMAT_I1);
	lv_display_set_buffers(_display, display_buffer, NULL, sizeof(display_buffer), LV_DISPLAY_RENDER_MODE_FULL);
	
	lv_tick_set_cb(lvgl_tick_cb);
	lv_display_set_flush_cb(_display, lvgl_flush_cb);
	lv_display_add_event_cb(_display, lvgl_rounder_cb, LV_EVENT_INVALIDATE_AREA, _display);

	lv_timer_handler();
}


void RenderService::refresh(void) {
    lv_refr_now(_display);

    if (refresh_counter < FAST_REFRESH_LIMIT) {
        EPD.fastRenderAndSleep(epd_frame_buffer);
        refresh_counter++;
    }
    else {
        EPD.renderAndSleep(epd_frame_buffer);
        refresh_counter = 0;
    }
}


void RenderService::full_refresh(void) {
    lv_refr_now(_display);

    EPD.renderAndSleep(epd_frame_buffer);
    refresh_counter = 0;
}


// Experimental
// TODO: get working
void RenderService::partial_refresh(void) {
    lv_refr_now(_display);

    EPD.partialRender(epd_frame_buffer);
    refresh_counter++;
}