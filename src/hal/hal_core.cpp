/*
 * HAL Core - Driver Dispatch
 * 
 * This file implements the public HAL API.
 * It dispatches calls to the registered drivers.
 * 
 * Simple function pointer dispatch - no virtual tables, no overhead.
 */

#include "hal_radio.h"
#include "hal_display.h"
#include "hal_input.h"
#include "hal_storage.h"

/*
 * Registered Drivers
 * 
 * Set by *_register() calls at startup.
 * NULL means no driver registered - fail gracefully.
 */
static const RadioDriver *g_radio = nullptr;
static const DisplayDriver *g_display = nullptr;
static const InputDriver *g_input = nullptr;
static const StorageDriver *g_storage = nullptr;

/* =========== Radio API =========== */

void radio_register(const RadioDriver *driver)
{
    g_radio = driver;
}

bool radio_init(void)
{
    if (!g_radio || !g_radio->init) return false;
    return g_radio->init();
}

bool radio_available(void)
{
    if (!g_radio || !g_radio->available) return false;
    return g_radio->available();
}

size_t radio_read(void *buf, size_t max_len)
{
    if (!g_radio || !g_radio->read) return 0;
    return g_radio->read(buf, max_len);
}

bool radio_send(const uint8_t *address, const void *data, size_t len)
{
    if (!g_radio || !g_radio->send) return false;
    return g_radio->send(address, data, len);
}

void radio_set_address(const uint8_t *address)
{
    if (g_radio && g_radio->set_address) {
        g_radio->set_address(address);
    }
}

void radio_set_power(RadioPALevel level)
{
    if (g_radio && g_radio->set_power) {
        g_radio->set_power(level);
    }
}

void radio_set_rate(RadioDataRate rate)
{
    if (g_radio && g_radio->set_rate) {
        g_radio->set_rate(rate);
    }
}

/* =========== Display API =========== */

void display_register(const DisplayDriver *driver)
{
    g_display = driver;
}

bool display_init(void)
{
    if (!g_display || !g_display->init) return false;
    return g_display->init();
}

void display_clear(void)
{
    if (g_display && g_display->clear) {
        g_display->clear();
    }
}

void display_refresh(void)
{
    if (g_display && g_display->refresh) {
        g_display->refresh();
    }
}

void display_set_cursor(uint16_t x, uint16_t y)
{
    if (g_display && g_display->set_cursor) {
        g_display->set_cursor(x, y);
    }
}

void display_set_text_size(uint8_t size)
{
    if (g_display && g_display->set_text_size) {
        g_display->set_text_size(size);
    }
}

void display_set_colors(DisplayColor fg, DisplayColor bg)
{
    if (g_display && g_display->set_colors) {
        g_display->set_colors(fg, bg);
    }
}

void display_set_font(DisplayFont font)
{
    if (g_display && g_display->set_font) {
        g_display->set_font(font);
    }
}

void display_print(const char *text)
{
    if (g_display && g_display->print && text) {
        g_display->print(text);
    }
}

void display_println(const char *text)
{
    if (g_display && g_display->println && text) {
        g_display->println(text);
    }
}

uint16_t display_get_width(void)
{
    if (g_display && g_display->get_width) {
        return g_display->get_width();
    }
    return 0;
}

uint16_t display_get_height(void)
{
    if (g_display && g_display->get_height) {
        return g_display->get_height();
    }
    return 0;
}

/* =========== Input API =========== */

void input_register(const InputDriver *driver)
{
    g_input = driver;
}

bool input_init(void)
{
    if (!g_input || !g_input->init) return false;
    return g_input->init();
}

void input_poll(void)
{
    if (g_input && g_input->poll) {
        g_input->poll();
    }
}

bool input_available(void)
{
    if (!g_input || !g_input->available) return false;
    return g_input->available();
}

InputEvent input_read(void)
{
    if (g_input && g_input->read) {
        return g_input->read();
    }
    InputEvent empty = {KEY_NONE, false};
    return empty;
}

/* =========== Storage API =========== */

void storage_register(const StorageDriver *driver)
{
    g_storage = driver;
}

bool storage_init(void)
{
    if (!g_storage || !g_storage->init) return false;
    return g_storage->init();
}

void storage_close(void)
{
    if (g_storage && g_storage->close) {
        g_storage->close();
    }
}

bool storage_put_string(const char *key, const char *value)
{
    if (!g_storage || !g_storage->put_string) return false;
    return g_storage->put_string(key, value);
}

bool storage_get_string(const char *key, char *value, size_t max_len)
{
    if (!g_storage || !g_storage->get_string) return false;
    return g_storage->get_string(key, value, max_len);
}

bool storage_put_int(const char *key, int32_t value)
{
    if (!g_storage || !g_storage->put_int) return false;
    return g_storage->put_int(key, value);
}

bool storage_get_int(const char *key, int32_t *value)
{
    if (!g_storage || !g_storage->get_int) return false;
    return g_storage->get_int(key, value);
}

bool storage_put_bytes(const char *key, const uint8_t *data, size_t len)
{
    if (!g_storage || !g_storage->put_bytes) return false;
    return g_storage->put_bytes(key, data, len);
}

size_t storage_get_bytes(const char *key, uint8_t *data, size_t max_len)
{
    if (!g_storage || !g_storage->get_bytes) return 0;
    return g_storage->get_bytes(key, data, max_len);
}

bool storage_exists(const char *key)
{
    if (!g_storage || !g_storage->exists) return false;
    return g_storage->exists(key);
}

bool storage_remove(const char *key)
{
    if (!g_storage || !g_storage->remove) return false;
    return g_storage->remove(key);
}

bool storage_clear(void)
{
    if (!g_storage || !g_storage->clear) return false;
    return g_storage->clear();
}
