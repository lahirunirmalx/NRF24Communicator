/*
 * ESP32 Preferences Storage Driver Header
 */

#ifndef DRV_STORAGE_ESP32_H
#define DRV_STORAGE_ESP32_H

#include "../hal/hal_storage.h"

/* Get the ESP32 storage driver for registration */
const StorageDriver* get_esp32_storage_driver(void);

#endif /* DRV_STORAGE_ESP32_H */
