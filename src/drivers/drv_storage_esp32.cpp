/*
 * ESP32 Preferences Storage Driver
 * 
 * Implementation of hal_storage.h using ESP32 Preferences library.
 * Uses Non-Volatile Storage (NVS) flash partition.
 * 
 * Handles wear leveling automatically.
 */

#include <Arduino.h>
#include <Preferences.h>

#include "../hal/hal_storage.h"

/*
 * Preferences instance
 */
static Preferences prefs;
static bool initialized = false;

/* Namespace for our app's data */
#define STORAGE_NAMESPACE "nrf24comm"

/*
 * Driver Implementation
 */

static bool esp32_storage_init(void)
{
    if (initialized) {
        return true;
    }
    
    /* Open in read-write mode */
    if (!prefs.begin(STORAGE_NAMESPACE, false)) {
        return false;
    }
    
    initialized = true;
    return true;
}

static void esp32_storage_close(void)
{
    if (initialized) {
        prefs.end();
        initialized = false;
    }
}

static bool esp32_storage_put_string(const char *key, const char *value)
{
    if (!initialized || !key || !value) {
        return false;
    }
    
    size_t written = prefs.putString(key, value);
    return (written > 0);
}

static bool esp32_storage_get_string(const char *key, char *value, size_t max_len)
{
    if (!initialized || !key || !value || max_len == 0) {
        return false;
    }
    
    if (!prefs.isKey(key)) {
        return false;
    }
    
    String str = prefs.getString(key, "");
    if (str.length() == 0) {
        return false;
    }
    
    strncpy(value, str.c_str(), max_len - 1);
    value[max_len - 1] = '\0';
    return true;
}

static bool esp32_storage_put_int(const char *key, int32_t value)
{
    if (!initialized || !key) {
        return false;
    }
    
    size_t written = prefs.putInt(key, value);
    return (written > 0);
}

static bool esp32_storage_get_int(const char *key, int32_t *value)
{
    if (!initialized || !key || !value) {
        return false;
    }
    
    if (!prefs.isKey(key)) {
        return false;
    }
    
    *value = prefs.getInt(key, 0);
    return true;
}

static bool esp32_storage_put_bytes(const char *key, const uint8_t *data, size_t len)
{
    if (!initialized || !key || !data || len == 0) {
        return false;
    }
    
    size_t written = prefs.putBytes(key, data, len);
    return (written == len);
}

static size_t esp32_storage_get_bytes(const char *key, uint8_t *data, size_t max_len)
{
    if (!initialized || !key || !data || max_len == 0) {
        return 0;
    }
    
    if (!prefs.isKey(key)) {
        return 0;
    }
    
    return prefs.getBytes(key, data, max_len);
}

static bool esp32_storage_exists(const char *key)
{
    if (!initialized || !key) {
        return false;
    }
    
    return prefs.isKey(key);
}

static bool esp32_storage_remove(const char *key)
{
    if (!initialized || !key) {
        return false;
    }
    
    return prefs.remove(key);
}

static bool esp32_storage_clear(void)
{
    if (!initialized) {
        return false;
    }
    
    return prefs.clear();
}

/*
 * Driver Registration Structure
 */
const StorageDriver esp32_storage_driver = {
    .name       = "ESP32-NVS",
    .init       = esp32_storage_init,
    .close      = esp32_storage_close,
    .put_string = esp32_storage_put_string,
    .get_string = esp32_storage_get_string,
    .put_int    = esp32_storage_put_int,
    .get_int    = esp32_storage_get_int,
    .put_bytes  = esp32_storage_put_bytes,
    .get_bytes  = esp32_storage_get_bytes,
    .exists     = esp32_storage_exists,
    .remove     = esp32_storage_remove,
    .clear      = esp32_storage_clear
};

/*
 * Get driver pointer for registration
 */
const StorageDriver* get_esp32_storage_driver(void)
{
    return &esp32_storage_driver;
}
