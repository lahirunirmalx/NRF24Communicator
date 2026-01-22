/*
 * SSD1306 OLED Display Driver Header
 */

#ifndef DRV_DISPLAY_SSD1306_H
#define DRV_DISPLAY_SSD1306_H

#include "../hal/hal_display.h"

/* Get the SSD1306 driver for registration */
const DisplayDriver* get_ssd1306_driver(void);

#endif /* DRV_DISPLAY_SSD1306_H */
