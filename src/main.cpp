#include <Arduino.h>
#include "drivers/elecrow_epd_driver.h"
#include "lvgl.h"


EPaperDisplay EPD;
uint8_t frameBuffer[27200];


void setup() {
	Serial.begin(115200);

	EPD.begin();
	
	memset(frameBuffer, 0x00, sizeof(frameBuffer));
	EPD.renderAndSleep(frameBuffer);

	delay(1000);

	memset(frameBuffer, 0xFF, sizeof(frameBuffer));
	EPD.renderAndSleep(frameBuffer);

	delay(1000);

	memset(frameBuffer, 0x00, sizeof(frameBuffer));
	EPD.renderAndSleep(frameBuffer);

	Serial.println("Setup complete.");
}


void loop() {
	// put your main code here, to run repeatedly:
}