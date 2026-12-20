#include <Arduino.h>
#include "drivers/elecrow_epd_driver.h"
#include "lvgl.h"


EPaperDisplay EPD;
uint8_t epd_frame_buffer[EPD.Y * EPD.SOURCE_BYTES * 2] = {0x00};


constexpr uint16_t VISIBLE_WIDTH_PX = EPD.X;
constexpr uint16_t VISIBLE_LEFT_WIDTH_PX = VISIBLE_WIDTH_PX >> 1;
constexpr uint16_t SEAM_SRC_BYTE_INDEX = VISIBLE_LEFT_WIDTH_PX >> 3;
constexpr uint16_t SEAM_SRC_X_PX = SEAM_SRC_BYTE_INDEX << 3;
constexpr uint16_t LEFT_PANEL_SEAM_BYTE_INDEX = SEAM_SRC_BYTE_INDEX;
constexpr uint16_t RIGHT_PANEL_SEAM_BYTE_INDEX = SEAM_SRC_BYTE_INDEX + 1;


uint32_t lvgl_tick_cb(void) {
	return millis();
}


void lvgl_flush_cb(lv_display_t* disp, const lv_area_t* area, uint8_t* px_buf) {
	px_buf += 8; // skip the unneeded color palette

	// uint16_t start_byte_index = (area->x1 + area->y1 * EPD.X) >> 3;
	// uint8_t affected_bytes_per_row = area->x2 >> 3 - area->x1 >> 3 + 1;

	// for (uint16_t row = area->y1; row <= area->y2; row++) {
	// 	for (uint16_t row_byte_offset = 0; row_byte_offset < affected_bytes_per_row; row_byte_offset++) {
	// 		uint16_t lvgl_byte_index = (area->x1 + row * EPD.Y) >> 3 + row_byte_offset;
	// 		uint16_t epd_byte_index = lvgl_byte_index + row;
	// 		epd_frame_buffer[epd_byte_index] = px_buf[lvgl_byte_index];
	// 	}
	// }

	const uint32_t width = area->x2 - area->x1 + 1;
	const uint32_t height = area->y2 - area->y1 + 1;
	const uint32_t srcBytesPerRow = width >> 3;

	for (uint32_t row = 0; row < height; row++) {
		const uint32_t dstRowIndex = area->y1 + row;
		uint8_t* dstRow = &epd_frame_buffer[dstRowIndex * EPD.SOURCE_BYTES * 2 + (area->x1 >> 3)];
		const uint8_t* srcRow = px_buf + row * srcBytesPerRow;

		for (uint16_t i = 0; i < srcBytesPerRow; i++) {
			const uint16_t x = area->x1 + i * 8;
			const uint8_t src = srcRow[i];

			if (x < SEAM_SRC_X_PX) {
				dstRow[x >> 3] = src;
			}
			else if (x == SEAM_SRC_X_PX) {
				dstRow[LEFT_PANEL_SEAM_BYTE_INDEX]  = (src & 0xF0) | 0x0F;
				dstRow[RIGHT_PANEL_SEAM_BYTE_INDEX] = 0xF0 | (src & 0x0F);
			}
			else {
				dstRow[(x >> 3) + 1] = src;
			}
		}
	}

	lv_display_flush_ready(disp);
}


void lvgl_rounder_cb(lv_event_t* e) {
	lv_area_t* area = lv_event_get_invalidated_area(e);
	area->x1 &= ~0x7; // snaps x1 to the left side of the byte
	area->x2 |= 0x7; // snaps x2 to the right side of the byte
}


void setup() {
	EPD.begin();

	lv_init();

	static uint8_t display_buffer[EPD.X * EPD.Y / 8 + 8]; // full buffer (1 byte per 8 px) + LVGL palette
	lv_display_t* display = lv_display_create(EPD.X, EPD.Y);
	lv_display_set_color_format(display, LV_COLOR_FORMAT_I1);
	lv_display_set_buffers(display, display_buffer, NULL, sizeof(display_buffer), LV_DISPLAY_RENDER_MODE_FULL);
	
	lv_tick_set_cb(lvgl_tick_cb);
	lv_display_set_flush_cb(display, lvgl_flush_cb);
	lv_display_add_event_cb(display, lvgl_rounder_cb, LV_EVENT_INVALIDATE_AREA, display);

	lv_timer_handler();

	lv_obj_t* label = lv_label_create(lv_screen_active());
	lv_label_set_text(label, "Hello world");
	lv_obj_align(label, LV_ALIGN_CENTER, 0, 0);

	lv_obj_set_style_bg_color(lv_screen_active(), lv_color_white(), LV_PART_MAIN);
	lv_obj_set_style_bg_opa(lv_screen_active(), LV_OPA_COVER, LV_PART_MAIN);
	lv_obj_set_style_text_color(label, lv_color_black(), LV_PART_MAIN);

	lv_refr_now(display);
	EPD.renderAndSleep(epd_frame_buffer);
}


void loop() {
	lv_timer_handler();
	delay(5); // Stand-in for code that runs between LVGL timer ticks
}