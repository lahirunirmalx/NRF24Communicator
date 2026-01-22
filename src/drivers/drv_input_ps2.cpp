/*
 * PS2 Keyboard + Button Input Driver
 * 
 * Implementation of hal_input.h for:
 * - PS2 Keyboard (main text input)
 * - OneButton boot button (quick actions)
 * 
 * Both are combined into a single input stream.
 */

#include <Arduino.h>
#include <PS2Keyboard.h>
#include <OneButton.h>

#include "../hal/hal_config.h"
#include "../hal/hal_input.h"

/*
 * Hardware instances
 */
static PS2Keyboard keyboard;
static OneButton bootButton(PIN_BOOT_BUTTON, true);

/*
 * Event queue
 * 
 * Simple ring buffer for pending events.
 * Button callbacks push events, poll/read consumes them.
 */
#define EVENT_QUEUE_SIZE 8
static InputEvent event_queue[EVENT_QUEUE_SIZE];
static volatile uint8_t queue_head = 0;
static volatile uint8_t queue_tail = 0;

static void queue_push(InputEvent evt)
{
    uint8_t next = (queue_head + 1) % EVENT_QUEUE_SIZE;
    if (next != queue_tail) {  /* Not full */
        event_queue[queue_head] = evt;
        queue_head = next;
    }
}

static bool queue_empty(void)
{
    return queue_head == queue_tail;
}

static InputEvent queue_pop(void)
{
    InputEvent evt = {KEY_NONE, false};
    if (!queue_empty()) {
        evt = event_queue[queue_tail];
        queue_tail = (queue_tail + 1) % EVENT_QUEUE_SIZE;
    }
    return evt;
}

/*
 * Button callbacks
 */
static void on_button_click(void)
{
    InputEvent evt = {KEY_BUTTON_CLICK, true};
    queue_push(evt);
}

static void on_button_long_press(void)
{
    InputEvent evt = {KEY_BUTTON_LONG_PRESS, true};
    queue_push(evt);
}

/*
 * PS2 to generic key code translation
 */
static InputEvent translate_ps2_key(char c)
{
    InputEvent evt = {0, false};
    
    /* Special keys */
    switch (c) {
        case PS2_ENTER:
            evt.key = KEY_ENTER;
            evt.is_special = true;
            return evt;
            
        case PS2_ESC:
            evt.key = KEY_ESC;
            evt.is_special = true;
            return evt;
            
        case PS2_DELETE:
            evt.key = KEY_DELETE;
            evt.is_special = true;
            return evt;
            
        case PS2_TAB:
            evt.key = KEY_TAB;
            evt.is_special = true;
            return evt;
            
        case PS2_UPARROW:
            evt.key = KEY_UP;
            evt.is_special = true;
            return evt;
            
        case PS2_DOWNARROW:
            evt.key = KEY_DOWN;
            evt.is_special = true;
            return evt;
            
        case PS2_LEFTARROW:
            evt.key = KEY_LEFT;
            evt.is_special = true;
            return evt;
            
        case PS2_RIGHTARROW:
            evt.key = KEY_RIGHT;
            evt.is_special = true;
            return evt;
            
        case PS2_PAGEUP:
            evt.key = KEY_PAGE_UP;
            evt.is_special = true;
            return evt;
            
        case PS2_PAGEDOWN:
            evt.key = KEY_PAGE_DOWN;
            evt.is_special = true;
            return evt;
    }
    
    /* Printable ASCII */
    if (c >= 32 && c < 127) {
        evt.key = (uint8_t)c;
        evt.is_special = false;
        return evt;
    }
    
    /* Unknown - ignore */
    evt.key = KEY_NONE;
    return evt;
}

/*
 * Driver Implementation
 */

static bool ps2_input_init(void)
{
    keyboard.begin(PIN_KB_DATA, PIN_KB_IRQ);
    
    bootButton.attachClick(on_button_click);
    bootButton.attachLongPressStart(on_button_long_press);
    
    /* Clear queue */
    queue_head = 0;
    queue_tail = 0;
    
    return true;
}

static void ps2_input_poll(void)
{
    /* Process button state */
    bootButton.tick();
    
    /* Read keyboard and queue events */
    while (keyboard.available()) {
        char c = keyboard.read();
        InputEvent evt = translate_ps2_key(c);
        if (evt.key != KEY_NONE) {
            queue_push(evt);
        }
    }
}

static bool ps2_input_available(void)
{
    return !queue_empty();
}

static InputEvent ps2_input_read(void)
{
    return queue_pop();
}

/*
 * Driver Registration Structure
 */
const InputDriver ps2_input_driver = {
    .name      = "PS2+Button",
    .init      = ps2_input_init,
    .poll      = ps2_input_poll,
    .available = ps2_input_available,
    .read      = ps2_input_read
};

/*
 * Get driver pointer for registration
 */
const InputDriver* get_ps2_input_driver(void)
{
    return &ps2_input_driver;
}
