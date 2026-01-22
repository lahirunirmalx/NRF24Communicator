/*
 * Storage Hardware Abstraction Layer
 * 
 * Abstract interface for persistent storage.
 * Implement this for ESP32 Preferences, EEPROM, SPIFFS, etc.
 * 
 * Simple key-value storage for configuration data.
 */

#ifndef HAL_STORAGE_H
#define HAL_STORAGE_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Storage Interface Functions
 */

typedef bool (*storage_init_fn)(void);
typedef void (*storage_close_fn)(void);

/* String operations */
typedef bool (*storage_put_string_fn)(const char *key, const char *value);
typedef bool (*storage_get_string_fn)(const char *key, char *value, size_t max_len);

/* Integer operations */
typedef bool (*storage_put_int_fn)(const char *key, int32_t value);
typedef bool (*storage_get_int_fn)(const char *key, int32_t *value);

/* Bytes operations */
typedef bool (*storage_put_bytes_fn)(const char *key, const uint8_t *data, size_t len);
typedef size_t (*storage_get_bytes_fn)(const char *key, uint8_t *data, size_t max_len);

/* Check if key exists */
typedef bool (*storage_exists_fn)(const char *key);

/* Remove key */
typedef bool (*storage_remove_fn)(const char *key);

/* Clear all stored data */
typedef bool (*storage_clear_fn)(void);

/*
 * Storage Driver Structure
 */
typedef struct {
    const char *name;
    storage_init_fn         init;
    storage_close_fn        close;
    storage_put_string_fn   put_string;
    storage_get_string_fn   get_string;
    storage_put_int_fn      put_int;
    storage_get_int_fn      get_int;
    storage_put_bytes_fn    put_bytes;
    storage_get_bytes_fn    get_bytes;
    storage_exists_fn       exists;
    storage_remove_fn       remove;
    storage_clear_fn        clear;
} StorageDriver;

/*
 * Public API
 */

void storage_register(const StorageDriver *driver);

bool storage_init(void);
void storage_close(void);

bool storage_put_string(const char *key, const char *value);
bool storage_get_string(const char *key, char *value, size_t max_len);

bool storage_put_int(const char *key, int32_t value);
bool storage_get_int(const char *key, int32_t *value);

bool storage_put_bytes(const char *key, const uint8_t *data, size_t len);
size_t storage_get_bytes(const char *key, uint8_t *data, size_t max_len);

bool storage_exists(const char *key);
bool storage_remove(const char *key);
bool storage_clear(void);

#ifdef __cplusplus
}
#endif

#endif /* HAL_STORAGE_H */
