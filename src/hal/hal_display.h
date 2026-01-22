/*
 * Display Hardware Abstraction Layer
 * 
 * Abstract interface for displays.
 * Implement this for SSD1306, SH1106, ST7735, ILI9341, etc.
 * 
 * This is a simple text-oriented display interface.
 * For graphics-heavy apps, you'd extend this.
 */

#ifndef HAL_DISPLAY_H
#define HAL_DISPLAY_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Text Colors
 * Simple: foreground and background.
 */
typedef enum {
    DISPLAY_COLOR_BLACK = 0,
    DISPLAY_COLOR_WHITE = 1
} DisplayColor;

/*
 * Font Sizes
 * Abstracted sizes. Driver maps to actual fonts.
 */
typedef enum {
    DISPLAY_FONT_SMALL = 0,     /* Default 6x8 or similar */
    DISPLAY_FONT_MEDIUM,        /* 9pt proportional */
    DISPLAY_FONT_LARGE          /* For emphasis */
} DisplayFont;

/*
 * Display Interface Functions
 */

typedef bool (*display_init_fn)(void);
typedef void (*display_clear_fn)(void);
typedef void (*display_refresh_fn)(void);
typedef void (*display_set_cursor_fn)(uint16_t x, uint16_t y);
typedef void (*display_set_text_size_fn)(uint8_t size);
typedef void (*display_set_colors_fn)(DisplayColor fg, DisplayColor bg);
typedef void (*display_set_font_fn)(DisplayFont font);
typedef void (*display_print_fn)(const char *text);
typedef void (*display_println_fn)(const char *text);
typedef uint16_t (*display_get_width_fn)(void);
typedef uint16_t (*display_get_height_fn)(void);

/*
 * Display Driver Structure
 */
typedef struct {
    const char *name;
    display_init_fn         init;
    display_clear_fn        clear;
    display_refresh_fn      refresh;
    display_set_cursor_fn   set_cursor;
    display_set_text_size_fn set_text_size;
    display_set_colors_fn   set_colors;
    display_set_font_fn     set_font;
    display_print_fn        print;
    display_println_fn      println;
    display_get_width_fn    get_width;
    display_get_height_fn   get_height;
} DisplayDriver;

/*
 * Public API
 */

void display_register(const DisplayDriver *driver);

bool display_init(void);
void display_clear(void);
void display_refresh(void);
void display_set_cursor(uint16_t x, uint16_t y);
void display_set_text_size(uint8_t size);
void display_set_colors(DisplayColor fg, DisplayColor bg);
void display_set_font(DisplayFont font);
void display_print(const char *text);
void display_println(const char *text);
uint16_t display_get_width(void);
uint16_t display_get_height(void);

#ifdef __cplusplus
}
#endif

#endif /* HAL_DISPLAY_H */
