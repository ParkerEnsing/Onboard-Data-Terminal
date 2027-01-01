#include <Arduino.h>
#include "lvgl.h"
#include "services/render_service.h"


void setup() {
	RenderService::begin();

	lv_obj_t* label = lv_label_create(lv_screen_active());
	lv_label_set_text(label, "Hello world");
	lv_obj_align(label, LV_ALIGN_CENTER, 0, 0);

	lv_obj_t* arc = lv_arc_create(lv_screen_active());
	lv_arc_set_range(arc, 0, 60);
	lv_arc_set_rotation(arc, -90);
	lv_arc_set_bg_start_angle(arc, 0);
	lv_arc_set_bg_end_angle(arc, 360);
	lv_obj_align(arc, LV_ALIGN_CENTER, 0, 0);

	lv_obj_set_style_bg_color(lv_screen_active(), lv_color_white(), LV_PART_MAIN);
	lv_obj_set_style_bg_opa(lv_screen_active(), LV_OPA_COVER, LV_PART_MAIN);

	lv_obj_set_style_text_color(label, lv_color_black(), LV_PART_MAIN);

	RenderService::full_refresh();

	char str[20];
	for (int i = 0; i < 61; i++) {
		sprintf(str, "%d", i);
		lv_label_set_text(label, str);
		lv_arc_set_value(arc, i);
		RenderService::partial_refresh();
		delay(1000);
	}
}


void loop() {
	lv_timer_handler();
	delay(5); // Stand-in for code that runs between LVGL timer ticks
}