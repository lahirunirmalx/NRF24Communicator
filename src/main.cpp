/*
 * NRF24 Radio Communicator
 * 
 * A peer-to-peer text messaging device.
 * 
 * Hardware is abstracted through the HAL layer.
 * To change hardware, swap the drivers in setup().
 */

#include <Arduino.h>
#include "main.h"

/* HAL interfaces */
#include "hal/hal_config.h"
#include "hal/hal_radio.h"
#include "hal/hal_display.h"
#include "hal/hal_input.h"
#include "hal/hal_storage.h"

/* Hardware drivers - swap these for different hardware */
#include "drivers/drv_radio_nrf24.h"
#include "drivers/drv_display_ssd1306.h"
#include "drivers/drv_input_ps2.h"
#include "drivers/drv_storage_esp32.h"

/*
 * Message Inbox - Ring Buffer
 */
#define INBOX_CAPACITY MAX_MESSAGES
static Message inbox[INBOX_CAPACITY];
static size_t inbox_head = 0;
static size_t inbox_count = 0;

/*
 * Application State
 */
static AppState app_state = STATE_HOME;
static int selected_item = 0;

/* Communication addresses */
static uint8_t my_address[6] = DEFAULT_ADDRESS;
static uint8_t send_address[6] = {0};

/* Input buffer for keyboard entry */
static char input_buffer[BUFFER_SIZE] = {0};
static size_t input_len = 0;

/* Scratch buffer */
static char addr_str[8] = {0};

/* Timing for auto-return states */
static uint32_t state_timer = 0;

/* Settings menu items */
#define SETTINGS_MENU_SIZE 2
static const char *settings_menu[] = {
    "Set My Address",
    "Back to Home"
};
static int settings_selected = 0;

/* Flag to track if storage is available */
static bool storage_available = false;

/*
 * Inbox Ring Buffer Operations
 */

void storeMessage(const Message &msg)
{
    size_t write_pos;
    
    if (inbox_count < INBOX_CAPACITY) {
        write_pos = (inbox_head + inbox_count) % INBOX_CAPACITY;
        inbox_count++;
    } else {
        write_pos = inbox_head;
        inbox_head = (inbox_head + 1) % INBOX_CAPACITY;
    }
    
    inbox[write_pos] = msg;
}

bool getMessage(size_t index, Message *out)
{
    if (index >= inbox_count || !out) {
        return false;
    }
    
    size_t actual_pos = (inbox_head + index) % INBOX_CAPACITY;
    *out = inbox[actual_pos];
    return true;
}

void markMessageRead(size_t index)
{
    if (index >= inbox_count) return;
    
    size_t actual_pos = (inbox_head + index) % INBOX_CAPACITY;
    inbox[actual_pos].isRead = true;
}

size_t getInboxSize(void)
{
    return inbox_count;
}

void clearInbox(void)
{
    inbox_head = 0;
    inbox_count = 0;
}

/*
 * Address Utilities
 */

void addressToString(const uint8_t *address, char *output, size_t output_size)
{
    if (!address || !output || output_size == 0) return;
    
    size_t copy_len = (output_size - 1 < 6) ? output_size - 1 : 6;
    
    for (size_t i = 0; i < copy_len; i++) {
        output[i] = (char)address[i];
    }
    output[copy_len] = '\0';
}

bool stringToAddress(const char *input, size_t len, uint8_t *address)
{
    if (!input || !address || len != ADDRESS_LENGTH) {
        return false;
    }
    
    memset(address, 0, 6);
    for (size_t i = 0; i < ADDRESS_LENGTH; i++) {
        address[i] = (uint8_t)input[i];
    }
    address[5] = '\0';
    
    return true;
}

void addressUp(char *addr_buf, size_t buf_size)
{
    if (!addr_buf || buf_size < 6) return;
    
    long num = 0;
    for (size_t i = 0; i < ADDRESS_LENGTH && addr_buf[i]; i++) {
        if (addr_buf[i] >= '0' && addr_buf[i] <= '9') {
            num = num * 10 + (addr_buf[i] - '0');
        }
    }
    
    num++;
    if (num > 99999) num = 99999;
    
    snprintf(addr_buf, buf_size, "%05ld", num);
}

void addressDown(char *addr_buf, size_t buf_size)
{
    if (!addr_buf || buf_size < 6) return;
    
    long num = 0;
    for (size_t i = 0; i < ADDRESS_LENGTH && addr_buf[i]; i++) {
        if (addr_buf[i] >= '0' && addr_buf[i] <= '9') {
            num = num * 10 + (addr_buf[i] - '0');
        }
    }
    
    if (num > 0) num--;
    
    snprintf(addr_buf, buf_size, "%05ld", num);
}

/*
 * Input Buffer Management
 */

static void inputClear(void)
{
    memset(input_buffer, 0, sizeof(input_buffer));
    input_len = 0;
}

static void inputAppend(char c)
{
    if (input_len < BUFFER_SIZE - 1) {
        input_buffer[input_len++] = c;
        input_buffer[input_len] = '\0';
    }
}

static void inputBackspace(void)
{
    if (input_len > 0) {
        input_len--;
        input_buffer[input_len] = '\0';
    }
}

/*
 * UI Helpers
 */

void trimString(char *dest, size_t dest_size, const char *src, size_t max_chars)
{
    if (!dest || dest_size == 0) return;
    
    if (!src) {
        dest[0] = '\0';
        return;
    }
    
    size_t src_len = strlen(src);
    size_t copy_len = src_len;
    
    if (copy_len > max_chars) copy_len = max_chars;
    if (copy_len >= dest_size) copy_len = dest_size - 1;
    
    memcpy(dest, src, copy_len);
    dest[copy_len] = '\0';
}

void getBarString(char *dest, size_t dest_size, uint32_t length)
{
    if (!dest || dest_size == 0) return;
    
    if (length == 0) {
        dest[0] = '\0';
        return;
    }
    
    size_t fill_len = (length >= dest_size) ? dest_size - 1 : length;
    memset(dest, '=', fill_len);
    dest[fill_len] = '\0';
}

/*
 * Address Persistence
 * 
 * Load address from flash on boot, save when changed.
 */

static bool loadMyAddress(void)
{
    if (!storage_available) {
        return false;
    }
    
    char addr_buf[8] = {0};
    
    if (!storage_get_string(STORAGE_KEY_MY_ADDRESS, addr_buf, sizeof(addr_buf))) {
        return false;
    }
    
    /* Validate: must be exactly 5 characters */
    if (strlen(addr_buf) != ADDRESS_LENGTH) {
        return false;
    }
    
    return stringToAddress(addr_buf, ADDRESS_LENGTH, my_address);
}

static bool saveMyAddress(void)
{
    if (!storage_available) {
        return false;
    }
    
    char addr_buf[8];
    addressToString(my_address, addr_buf, sizeof(addr_buf));
    
    return storage_put_string(STORAGE_KEY_MY_ADDRESS, addr_buf);
}

/*
 * UI Rendering Functions
 */

static void renderHomeHeader(const char *node_addr, uint32_t channel, 
                              uint32_t bar_val, uint32_t count)
{
    char row1[22];
    char row2[22];
    char bar[16];
    
    display_clear();
    display_set_text_size(1);
    display_set_cursor(0, 0);
    display_set_colors(DISPLAY_COLOR_WHITE, DISPLAY_COLOR_BLACK);
    
    snprintf(row1, sizeof(row1), "[Node] %-5s [ch] %lu",
             node_addr ? node_addr : "?????", (unsigned long)channel);
    display_println(row1);
    
    getBarString(bar, sizeof(bar), bar_val > 15 ? 15 : bar_val);
    snprintf(row2, sizeof(row2), "[%-15s] %02lu", bar, (unsigned long)count);
    display_println(row2);
}

/*
 * Radio Operations
 */

static void checkIncomingMessages(void)
{
    if (radio_available()) {
        Message msg;
        size_t len = radio_read(&msg, sizeof(msg));
        if (len > 0) {
            storeMessage(msg);
            app_state = STATE_NEW_MESSAGE;
        }
    }
}

static bool sendMessage(const uint8_t *dest, const Message *msg)
{
    return radio_send(dest, msg, sizeof(Message));
}

/*
 * Input Handler
 */

static void handleInput(void)
{
    if (!input_available()) return;
    
    InputEvent evt = input_read();
    
    /* Button events */
    if (evt.key == KEY_BUTTON_CLICK) {
        /* Quick ping */
        stringToAddress(DEFAULT_ADDRESS, 5, send_address);
        unsigned long now = millis();
        snprintf(input_buffer, sizeof(input_buffer), "PING @ %lu", now);
        input_len = strlen(input_buffer);
        app_state = STATE_SEND_MESSAGE;
        return;
    }
    
    if (evt.key == KEY_BUTTON_LONG_PRESS) {
        if (getInboxSize() == 0) {
            /* No messages - send ping */
            stringToAddress(DEFAULT_ADDRESS, 5, send_address);
            unsigned long now = millis();
            snprintf(input_buffer, sizeof(input_buffer), "PING @ %lu", now);
            input_len = strlen(input_buffer);
            app_state = STATE_SEND_MESSAGE;
        } else {
            selected_item = 0;
            app_state = STATE_READ_MESSAGE;
        }
        return;
    }
    
    /* Tab key - open settings from home */
    if (evt.key == KEY_TAB) {
        if (app_state == STATE_HOME) {
            app_state = STATE_SETTINGS;
            settings_selected = 0;
        }
        return;
    }
    
    /* Keyboard events */
    if (evt.key == KEY_ENTER) {
        switch (app_state) {
            case STATE_HOME:
            case STATE_NEW_MESSAGE:
                app_state = STATE_WRITE_ADDRESS;
                inputClear();
                break;
            case STATE_WRITE_ADDRESS:
                app_state = STATE_SET_ADDRESS;
                break;
            case STATE_WRITE_MESSAGE:
                app_state = STATE_SEND_MESSAGE;
                break;
            case STATE_READ_MESSAGE:
                app_state = STATE_WRITE_ADDRESS;
                inputClear();
                break;
            case STATE_SETTINGS:
                if (settings_selected == 0) {
                    /* Set My Address */
                    app_state = STATE_SET_MY_ADDRESS;
                    inputClear();
                    /* Pre-fill with current address */
                    addressToString(my_address, input_buffer, sizeof(input_buffer));
                    input_len = strlen(input_buffer);
                } else {
                    /* Back to Home */
                    app_state = STATE_HOME;
                }
                break;
            case STATE_SET_MY_ADDRESS:
                app_state = STATE_SAVE_MY_ADDRESS;
                break;
            default:
                break;
        }
        return;
    }
    
    if (evt.key == KEY_ESC) {
        if (app_state == STATE_SETTINGS || app_state == STATE_SET_MY_ADDRESS) {
            app_state = STATE_HOME;
        } else {
            app_state = STATE_HOME;
        }
        inputClear();
        return;
    }
    
    if (evt.key == KEY_DELETE) {
        if (app_state == STATE_WRITE_MESSAGE || 
            app_state == STATE_WRITE_ADDRESS ||
            app_state == STATE_SET_MY_ADDRESS) {
            inputBackspace();
        }
        return;
    }
    
    if (evt.key == KEY_UP) {
        if (app_state == STATE_HOME && selected_item > 0) {
            selected_item--;
        } else if (app_state == STATE_SETTINGS && settings_selected > 0) {
            settings_selected--;
        }
        return;
    }
    
    if (evt.key == KEY_DOWN) {
        if (app_state == STATE_HOME) {
            size_t max_idx = getInboxSize();
            if (max_idx > 0 && selected_item < (int)(max_idx - 1)) {
                selected_item++;
            }
        } else if (app_state == STATE_SETTINGS && settings_selected < SETTINGS_MENU_SIZE - 1) {
            settings_selected++;
        }
        return;
    }
    
    if (evt.key == KEY_PAGE_UP) {
        if (app_state == STATE_WRITE_ADDRESS || app_state == STATE_SET_MY_ADDRESS) {
            addressUp(input_buffer, sizeof(input_buffer));
            input_len = strlen(input_buffer);
        }
        return;
    }
    
    if (evt.key == KEY_PAGE_DOWN) {
        if (app_state == STATE_WRITE_ADDRESS || app_state == STATE_SET_MY_ADDRESS) {
            addressDown(input_buffer, sizeof(input_buffer));
            input_len = strlen(input_buffer);
        }
        return;
    }
    
    /* Printable character */
    if (input_is_printable(evt.key)) {
        if (app_state == STATE_WRITE_MESSAGE || 
            app_state == STATE_WRITE_ADDRESS ||
            app_state == STATE_SET_MY_ADDRESS) {
            inputAppend((char)evt.key);
        }
    }
}

/*
 * State Machine
 */

static void runStateMachine(void)
{
    switch (app_state) {
        
    case STATE_HOME:
    case STATE_NEW_MESSAGE:
    {
        addressToString(my_address, addr_str, sizeof(addr_str));
        renderHomeHeader(addr_str, 1, getInboxSize(), getInboxSize());
        
        size_t inbox_size = getInboxSize();
        
        if (inbox_size == 0) {
            display_println("<< Inbox Empty >>");
            break;
        }
        
        int top_pad = (selected_item >= HOME_SCREEN_SIZE) 
                      ? selected_item - TOP_MENU_PAD : 0;
        int max_visible = top_pad + HOME_SCREEN_SIZE;
        if (max_visible > (int)inbox_size) {
            max_visible = inbox_size;
        }
        
        for (int i = top_pad; i < max_visible; i++) {
            Message msg;
            if (!getMessage(i, &msg)) continue;
            
            char line[22];
            char addr_part[7];
            char text_part[10];
            
            addressToString(msg.address, addr_part, sizeof(addr_part));
            trimString(text_part, sizeof(text_part), msg.text, 9);
            
            if (i == selected_item) {
                display_set_colors(DISPLAY_COLOR_BLACK, DISPLAY_COLOR_WHITE);
            } else {
                display_set_colors(DISPLAY_COLOR_WHITE, DISPLAY_COLOR_BLACK);
            }
            
            snprintf(line, sizeof(line), "[%5s] %s%c",
                     addr_part, text_part, msg.isRead ? ' ' : '*');
            display_println(line);
        }
        display_set_colors(DISPLAY_COLOR_WHITE, DISPLAY_COLOR_BLACK);
        break;
    }
    
    case STATE_READ_MESSAGE:
    {
        Message msg;
        if (!getMessage(selected_item, &msg)) {
            app_state = STATE_HOME;
            break;
        }
        
        markMessageRead(selected_item);
        
        addressToString(msg.address, addr_str, sizeof(addr_str));
        renderHomeHeader(addr_str, 1, getInboxSize(), getInboxSize());
        
        display_set_font(DISPLAY_FONT_MEDIUM);
        display_set_cursor(0, 26);
        display_println(msg.text);
        display_set_font(DISPLAY_FONT_SMALL);
        break;
    }
    
    case STATE_WRITE_ADDRESS:
    {
        addressToString(my_address, addr_str, sizeof(addr_str));
        renderHomeHeader(addr_str, 1, getInboxSize(), getInboxSize());
        
        if (input_len == 0 && send_address[0] != 0) {
            addressToString(send_address, input_buffer, sizeof(input_buffer));
            input_len = strlen(input_buffer);
        }
        
        display_println("Enter Address:");
        display_set_text_size(2);
        display_set_cursor(10, 28);
        display_println(input_buffer);
        display_set_text_size(1);
        break;
    }
    
    case STATE_SET_ADDRESS:
    {
        if (input_len == ADDRESS_LENGTH) {
            if (stringToAddress(input_buffer, input_len, send_address)) {
                inputClear();
                app_state = STATE_WRITE_MESSAGE;
            } else {
                app_state = STATE_WRITE_ADDRESS;
            }
        } else {
            app_state = STATE_WRITE_ADDRESS;
        }
        break;
    }
    
    case STATE_WRITE_MESSAGE:
    {
        addressToString(send_address, addr_str, sizeof(addr_str));
        renderHomeHeader(addr_str, 1, getInboxSize(), input_len);
        
        display_set_font(DISPLAY_FONT_MEDIUM);
        display_set_cursor(0, 26);
        display_println(input_buffer);
        display_set_font(DISPLAY_FONT_SMALL);
        break;
    }
    
    case STATE_SEND_MESSAGE:
    {
        addressToString(send_address, addr_str, sizeof(addr_str));
        renderHomeHeader(addr_str, 1, 0, 0);
        display_println("Sending...");
        display_refresh();
        
        Message msg(my_address, input_buffer);
        
        if (sendMessage(send_address, &msg)) {
            app_state = STATE_SEND_SUCCESS;
        } else {
            app_state = STATE_SEND_FAILED;
        }
        
        inputClear();
        state_timer = millis();
        break;
    }
    
    case STATE_SEND_SUCCESS:
    {
        addressToString(send_address, addr_str, sizeof(addr_str));
        renderHomeHeader(addr_str, 1, 15, getInboxSize());
        
        display_set_font(DISPLAY_FONT_MEDIUM);
        display_set_cursor(0, 30);
        display_println("SENT");
        display_set_font(DISPLAY_FONT_SMALL);
        
        if (millis() - state_timer > 1500) {
            app_state = STATE_HOME;
        }
        break;
    }
    
    case STATE_SEND_FAILED:
    {
        addressToString(send_address, addr_str, sizeof(addr_str));
        renderHomeHeader(addr_str, 1, 0, getInboxSize());
        
        display_set_font(DISPLAY_FONT_MEDIUM);
        display_set_cursor(0, 30);
        display_println("FAILED");
        display_set_font(DISPLAY_FONT_SMALL);
        
        if (millis() - state_timer > 2000) {
            app_state = STATE_HOME;
        }
        break;
    }
    
    case STATE_SETTINGS:
    {
        display_clear();
        display_set_text_size(1);
        display_set_cursor(0, 0);
        display_set_colors(DISPLAY_COLOR_WHITE, DISPLAY_COLOR_BLACK);
        display_println("=== SETTINGS ===");
        display_println("");
        
        for (int i = 0; i < SETTINGS_MENU_SIZE; i++) {
            if (i == settings_selected) {
                display_set_colors(DISPLAY_COLOR_BLACK, DISPLAY_COLOR_WHITE);
            } else {
                display_set_colors(DISPLAY_COLOR_WHITE, DISPLAY_COLOR_BLACK);
            }
            display_print(i == settings_selected ? "> " : "  ");
            display_println(settings_menu[i]);
        }
        display_set_colors(DISPLAY_COLOR_WHITE, DISPLAY_COLOR_BLACK);
        
        /* Show current address */
        display_println("");
        display_print("Current: ");
        addressToString(my_address, addr_str, sizeof(addr_str));
        display_println(addr_str);
        
        if (storage_available) {
            display_println("[Flash: Available]");
        } else {
            display_println("[Flash: N/A]");
        }
        break;
    }
    
    case STATE_SET_MY_ADDRESS:
    {
        display_clear();
        display_set_text_size(1);
        display_set_cursor(0, 0);
        display_set_colors(DISPLAY_COLOR_WHITE, DISPLAY_COLOR_BLACK);
        display_println("SET MY ADDRESS");
        display_println("(5 digits, 0-9)");
        display_println("");
        
        display_println("New Address:");
        display_set_text_size(2);
        display_set_cursor(10, 32);
        display_println(input_buffer);
        display_set_text_size(1);
        
        display_set_cursor(0, 56);
        display_println("PgUp/PgDn: +/-  ESC: Cancel");
        break;
    }
    
    case STATE_SAVE_MY_ADDRESS:
    {
        /* Validate and save */
        if (input_len == ADDRESS_LENGTH) {
            if (stringToAddress(input_buffer, input_len, my_address)) {
                /* Update radio with new address */
                radio_set_address(my_address);
                
                /* Save to flash if available */
                bool saved = saveMyAddress();
                
                display_clear();
                display_set_text_size(1);
                display_set_cursor(0, 0);
                display_println("ADDRESS UPDATED");
                display_println("");
                display_set_text_size(2);
                display_set_cursor(10, 24);
                addressToString(my_address, addr_str, sizeof(addr_str));
                display_println(addr_str);
                display_set_text_size(1);
                display_set_cursor(0, 48);
                
                if (saved) {
                    display_println("Saved to flash!");
                } else {
                    display_println("(Not saved - RAM only)");
                }
                
                display_refresh();
                delay(1500);
                
                app_state = STATE_HOME;
            } else {
                app_state = STATE_SET_MY_ADDRESS;
            }
        } else {
            /* Invalid length - go back */
            app_state = STATE_SET_MY_ADDRESS;
        }
        
        inputClear();
        break;
    }
    
    case STATE_ERROR:
    default:
        renderHomeHeader("ERROR", 0, 0, 0);
        display_println("System Error");
        display_println("Press ESC");
        break;
    }
}

/*
 * Setup - Register Drivers and Initialize
 */

void setup(void)
{
    Serial.begin(115200);
    
    /*
     * Register hardware drivers
     * 
     * TO CHANGE HARDWARE: Replace these with different drivers.
     * Example: For LoRa radio, use get_lora_driver() instead.
     */
    radio_register(get_nrf24_driver());
    display_register(get_ssd1306_driver());
    input_register(get_ps2_input_driver());
    storage_register(get_esp32_storage_driver());
    
    /* Initialize display first for status messages */
    if (!display_init()) {
        Serial.println(F("Display init failed"));
        while (1) { delay(100); }
    }
    
    display_clear();
    display_set_text_size(1);
    display_set_colors(DISPLAY_COLOR_WHITE, DISPLAY_COLOR_BLACK);
    display_println("Initializing...");
    display_refresh();
    
    /* Initialize storage (optional - graceful degradation) */
    storage_available = storage_init();
    if (storage_available) {
        display_println("Flash: OK");
        
        /* Try to load saved address */
        if (loadMyAddress()) {
            char addr_buf[8];
            addressToString(my_address, addr_buf, sizeof(addr_buf));
            display_print("Addr: ");
            display_println(addr_buf);
        } else {
            display_println("Addr: Default");
        }
    } else {
        display_println("Flash: N/A");
    }
    display_refresh();
    
    /* Initialize radio */
    if (!radio_init()) {
        display_println("Radio FAILED!");
        display_refresh();
        Serial.println(F("Radio init failed"));
        while (1) { delay(100); }
    }
    
    /* Set our listening address (may have been loaded from flash) */
    radio_set_address(my_address);
    radio_set_power(RADIO_PA_HIGH);
    radio_set_rate(RADIO_RATE_1MBPS);
    
    /* Initialize input */
    if (!input_init()) {
        display_println("Input FAILED!");
        display_refresh();
        Serial.println(F("Input init failed"));
        while (1) { delay(100); }
    }
    
    display_println("Ready. Tab=Settings");
    display_refresh();
    delay(1000);
    
    app_state = STATE_HOME;
}

/*
 * Main Loop
 */

void loop(void)
{
    input_poll();
    checkIncomingMessages();
    handleInput();
    runStateMachine();
    display_refresh();
}
