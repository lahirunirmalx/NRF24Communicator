/*
 * Radio Hardware Abstraction Layer
 * 
 * Abstract interface for radio transceivers.
 * Implement this for NRF24, LoRa, CC1101, etc.
 * 
 * Design principle: C-style interface, no virtual functions.
 * Why? Embedded. No RTTI overhead. Simple.
 */

#ifndef HAL_RADIO_H
#define HAL_RADIO_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Radio Power Levels
 * Map these to your radio's actual levels.
 */
typedef enum {
    RADIO_PA_MIN = 0,
    RADIO_PA_LOW,
    RADIO_PA_HIGH,
    RADIO_PA_MAX
} RadioPALevel;

/*
 * Radio Data Rates
 * Common rates. Not all radios support all rates.
 */
typedef enum {
    RADIO_RATE_250KBPS = 0,
    RADIO_RATE_1MBPS,
    RADIO_RATE_2MBPS
} RadioDataRate;

/*
 * Radio Interface Functions
 * 
 * Each radio driver must implement these.
 * Call the _register function at startup to set the active driver.
 */

/* Initialize radio hardware. Returns true on success. */
typedef bool (*radio_init_fn)(void);

/* Check if data is available to read */
typedef bool (*radio_available_fn)(void);

/* Read received data into buffer. Returns bytes read, 0 on failure. */
typedef size_t (*radio_read_fn)(void *buf, size_t max_len);

/* Send data to address. Returns true on success (ACK received). */
typedef bool (*radio_send_fn)(const uint8_t *address, const void *data, size_t len);

/* Set this node's listening address */
typedef void (*radio_set_address_fn)(const uint8_t *address);

/* Set power level */
typedef void (*radio_set_power_fn)(RadioPALevel level);

/* Set data rate */
typedef void (*radio_set_rate_fn)(RadioDataRate rate);

/*
 * Radio Driver Structure
 * 
 * Each implementation fills this out and registers it.
 */
typedef struct {
    const char *name;
    radio_init_fn       init;
    radio_available_fn  available;
    radio_read_fn       read;
    radio_send_fn       send;
    radio_set_address_fn set_address;
    radio_set_power_fn  set_power;
    radio_set_rate_fn   set_rate;
} RadioDriver;

/*
 * Public API
 * 
 * Application code calls these. They dispatch to the registered driver.
 */

/* Register a radio driver. Call before radio_init(). */
void radio_register(const RadioDriver *driver);

/* Initialize the radio. Returns true on success. */
bool radio_init(void);

/* Check if data is available */
bool radio_available(void);

/* Read data. Returns bytes read. */
size_t radio_read(void *buf, size_t max_len);

/* Send data to address. Returns true on success. */
bool radio_send(const uint8_t *address, const void *data, size_t len);

/* Set listening address */
void radio_set_address(const uint8_t *address);

/* Set power level */
void radio_set_power(RadioPALevel level);

/* Set data rate */
void radio_set_rate(RadioDataRate rate);

#ifdef __cplusplus
}
#endif

#endif /* HAL_RADIO_H */
