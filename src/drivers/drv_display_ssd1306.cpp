/*
 * SSD1306 OLED Display Driver
 * 
 * Implementation of hal_display.h for SSD1306 OLED displays.
 * Uses the Adafruit SSD1306 library.
 */

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Fonts/FreeMono9pt7b.h>

#include "../hal/hal_config.h"
#include "../hal/hal_display.h"

/*
 * Hardware instance
 */
static Adafruit_SSD1306 oled(DISPLAY_WIDTH, DISPLAY_HEIGHT, &Wire, -1);
static bool initialized = false;

/*
 * Driver Implementation
 */

static bool ssd1306_init(void)
{
    /* Initialize I2C with configured pins */
    Wire.begin(PIN_SDA, PIN_SCL);
    
    if (!oled.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDR)) {
        return false;
    }
    
    oled.clearDisplay();
    oled.setTextSize(1);
    oled.setTextColor(WHITE);
    oled.setCursor(0, 0);
    oled.display();
    
    initialized = true;
    return true;
}

static void ssd1306_clear(void)
{
    if (!initialized) return;
    oled.clearDisplay();
}

static void ssd1306_refresh(void)
{
    if (!initialized) return;
    oled.display();
}

static void ssd1306_set_cursor(uint16_t x, uint16_t y)
{
    if (!initialized) return;
    oled.setCursor(x, y);
}

static void ssd1306_set_text_size(uint8_t size)
{
    if (!initialized) return;
    oled.setTextSize(size > 0 ? size : 1);
}

static void ssd1306_set_colors(DisplayColor fg, DisplayColor bg)
{
    if (!initialized) return;
    
    uint16_t fg_color = (fg == DISPLAY_COLOR_WHITE) ? WHITE : BLACK;
    uint16_t bg_color = (bg == DISPLAY_COLOR_WHITE) ? WHITE : BLACK;
    
    oled.setTextColor(fg_color, bg_color);
}

static void ssd1306_set_font(DisplayFont font)
{
    if (!initialized) return;
    
    switch (font) {
        case DISPLAY_FONT_MEDIUM:
            oled.setFont(&FreeMono9pt7b);
            break;
        case DISPLAY_FONT_LARGE:
            oled.setFont(&FreeMono9pt7b);  /* Could use bigger font */
            break;
        case DISPLAY_FONT_SMALL:
        default:
            oled.setFont();  /* Built-in 6x8 font */
            break;
    }
}

static void ssd1306_print(const char *text)
{
    if (!initialized || !text) return;
    oled.print(text);
}

static void ssd1306_println(const char *text)
{
    if (!initialized || !text) return;
    oled.println(text);
}

static uint16_t ssd1306_get_width(void)
{
    return DISPLAY_WIDTH;
}

static uint16_t ssd1306_get_height(void)
{
    return DISPLAY_HEIGHT;
}

/*
 * Driver Registration Structure
 */
const DisplayDriver ssd1306_driver = {
    .name          = "SSD1306",
    .init          = ssd1306_init,
    .clear         = ssd1306_clear,
    .refresh       = ssd1306_refresh,
    .set_cursor    = ssd1306_set_cursor,
    .set_text_size = ssd1306_set_text_size,
    .set_colors    = ssd1306_set_colors,
    .set_font      = ssd1306_set_font,
    .print         = ssd1306_print,
    .println       = ssd1306_println,
    .get_width     = ssd1306_get_width,
    .get_height    = ssd1306_get_height
};

/*
 * Get driver pointer for registration
 */
const DisplayDriver* get_ssd1306_driver(void)
{
    return &ssd1306_driver;
}
