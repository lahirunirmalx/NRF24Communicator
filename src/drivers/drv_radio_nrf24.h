/*
 * NRF24L01+ Radio Driver Header
 */

#ifndef DRV_RADIO_NRF24_H
#define DRV_RADIO_NRF24_H

#include "../hal/hal_radio.h"

/* Get the NRF24 driver for registration */
const RadioDriver* get_nrf24_driver(void);

#endif /* DRV_RADIO_NRF24_H */
