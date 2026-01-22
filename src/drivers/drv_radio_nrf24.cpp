/*
 * NRF24L01+ Radio Driver
 * 
 * Implementation of hal_radio.h for NRF24L01+ transceivers.
 * Uses the RF24 library.
 */

#include <Arduino.h>
#include <SPI.h>
#include <RF24.h>

#include "../hal/hal_config.h"
#include "../hal/hal_radio.h"

/*
 * Hardware instance
 */
static RF24 nrf_radio(PIN_RF_CE, PIN_RF_CS);
static uint8_t listening_address[6] = {0};

/*
 * Driver Implementation
 */

static bool nrf24_init(void)
{
    /* Initialize SPI with configured pins */
    SPI.begin(PIN_SPI_SCK, PIN_SPI_MISO, PIN_SPI_MOSI);
    
    if (!nrf_radio.begin()) {
        return false;
    }
    
    /* Default configuration */
    nrf_radio.setPALevel(RF24_PA_HIGH);
    nrf_radio.setDataRate(RF24_1MBPS);
    nrf_radio.enableDynamicPayloads();
    nrf_radio.setRetries(5, 15);
    
    /* Start listening if address is set */
    if (listening_address[0] != 0) {
        nrf_radio.openReadingPipe(1, listening_address);
    }
    
    nrf_radio.startListening();
    
    return true;
}

static bool nrf24_available(void)
{
    return nrf_radio.available();
}

static size_t nrf24_read(void *buf, size_t max_len)
{
    if (!buf || max_len == 0) {
        return 0;
    }
    
    uint8_t payload_size = nrf_radio.getDynamicPayloadSize();
    
    if (payload_size == 0 || payload_size > max_len) {
        /* Flush bad packet */
        nrf_radio.flush_rx();
        return 0;
    }
    
    nrf_radio.read(buf, payload_size);
    return payload_size;
}

static bool nrf24_send(const uint8_t *address, const void *data, size_t len)
{
    if (!address || !data || len == 0) {
        return false;
    }
    
    nrf_radio.stopListening();
    nrf_radio.openWritingPipe(address);
    
    bool success = nrf_radio.write(data, len);
    
    nrf_radio.startListening();
    
    return success;
}

static void nrf24_set_address(const uint8_t *address)
{
    if (!address) return;
    
    memcpy(listening_address, address, 6);
    nrf_radio.openReadingPipe(1, listening_address);
}

static void nrf24_set_power(RadioPALevel level)
{
    rf24_pa_dbm_e rf_level;
    
    switch (level) {
        case RADIO_PA_MIN:  rf_level = RF24_PA_MIN;  break;
        case RADIO_PA_LOW:  rf_level = RF24_PA_LOW;  break;
        case RADIO_PA_HIGH: rf_level = RF24_PA_HIGH; break;
        case RADIO_PA_MAX:  rf_level = RF24_PA_MAX;  break;
        default:            rf_level = RF24_PA_HIGH; break;
    }
    
    nrf_radio.setPALevel(rf_level);
}

static void nrf24_set_rate(RadioDataRate rate)
{
    rf24_datarate_e rf_rate;
    
    switch (rate) {
        case RADIO_RATE_250KBPS: rf_rate = RF24_250KBPS; break;
        case RADIO_RATE_1MBPS:   rf_rate = RF24_1MBPS;   break;
        case RADIO_RATE_2MBPS:   rf_rate = RF24_2MBPS;   break;
        default:                 rf_rate = RF24_1MBPS;   break;
    }
    
    nrf_radio.setDataRate(rf_rate);
}

/*
 * Driver Registration Structure
 */
const RadioDriver nrf24_driver = {
    .name        = "NRF24L01+",
    .init        = nrf24_init,
    .available   = nrf24_available,
    .read        = nrf24_read,
    .send        = nrf24_send,
    .set_address = nrf24_set_address,
    .set_power   = nrf24_set_power,
    .set_rate    = nrf24_set_rate
};

/*
 * Get driver pointer for registration
 */
const RadioDriver* get_nrf24_driver(void)
{
    return &nrf24_driver;
}
