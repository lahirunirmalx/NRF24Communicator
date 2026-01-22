/*
 * Input Hardware Abstraction Layer
 * 
 * Abstract interface for input devices.
 * Covers keyboards, keypads, buttons, rotary encoders.
 * 
 * Design: Event-based input with key codes.
 * The driver translates hardware-specific codes to generic ones.
 */

#ifndef HAL_INPUT_H
#define HAL_INPUT_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Input Key Codes
 * 
 * Generic key codes. Each driver maps its hardware codes to these.
 * Printable ASCII (32-126) passed through as-is.
 */
typedef enum {
    /* Special keys - use values outside ASCII printable range */
    KEY_NONE        = 0,
    KEY_ENTER       = 0x0D,     /* Carriage return */
    KEY_ESC         = 0x1B,     /* Escape */
    KEY_BACKSPACE   = 0x08,     /* Backspace */
    KEY_TAB         = 0x09,     /* Tab */
    KEY_DELETE      = 0x7F,     /* Delete */
    
    /* Arrow keys - outside ASCII */
    KEY_UP          = 0x80,
    KEY_DOWN        = 0x81,
    KEY_LEFT        = 0x82,
    KEY_RIGHT       = 0x83,
    
    /* Page navigation */
    KEY_PAGE_UP     = 0x84,
    KEY_PAGE_DOWN   = 0x85,
    KEY_HOME        = 0x86,
    KEY_END         = 0x87,
    
    /* Function keys (if needed) */
    KEY_F1          = 0x90,
    KEY_F2          = 0x91,
    KEY_F3          = 0x92,
    KEY_F4          = 0x93,
    
    /* Button events - treated as keys */
    KEY_BUTTON_CLICK      = 0xA0,
    KEY_BUTTON_LONG_PRESS = 0xA1,
    KEY_BUTTON_DOUBLE     = 0xA2
    
} InputKeyCode;

/*
 * Input Event
 * 
 * Simple: a key was pressed.
 * For more complex input (modifiers, etc.), extend this.
 */
typedef struct {
    uint8_t key;        /* Key code (InputKeyCode or ASCII) */
    bool is_special;    /* True if not printable ASCII */
} InputEvent;

/*
 * Input Interface Functions
 */

typedef bool (*input_init_fn)(void);
typedef void (*input_poll_fn)(void);  /* Call in loop to process hardware */
typedef bool (*input_available_fn)(void);
typedef InputEvent (*input_read_fn)(void);

/*
 * Input Driver Structure
 */
typedef struct {
    const char *name;
    input_init_fn       init;
    input_poll_fn       poll;
    input_available_fn  available;
    input_read_fn       read;
} InputDriver;

/*
 * Public API
 */

void input_register(const InputDriver *driver);

bool input_init(void);
void input_poll(void);
bool input_available(void);
InputEvent input_read(void);

/*
 * Helper: Check if key is printable ASCII
 */
static inline bool input_is_printable(uint8_t key) {
    return (key >= 32 && key < 127);
}

#ifdef __cplusplus
}
#endif

#endif /* HAL_INPUT_H */
