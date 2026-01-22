/*
 * Hardware Configuration
 * 
 * All board-specific pin definitions live here.
 * One file to change when you wire things differently.
 * 
 * To support a new board: add a new #elif block.
 */

#ifndef HAL_CONFIG_H
#define HAL_CONFIG_H

/*
 * Board Selection
 * Define one of these in platformio.ini build_flags:
 *   -DBOARD_ESP32_DEV
 *   -DBOARD_ESP32_S3
 *   etc.
 * 
 * Default: ESP32 Dev Module
 */

#if defined(BOARD_ESP32_S3)
    /* ESP32-S3 DevKit pinout */
    
    /* OLED Display (I2C) */
    #define DISPLAY_WIDTH       128
    #define DISPLAY_HEIGHT      64
    #define OLED_I2C_ADDR       0x3C
    #define PIN_SDA             8
    #define PIN_SCL             9
    
    /* NRF24 Radio (SPI) */
    #define PIN_RF_CE           10
    #define PIN_RF_CS           11
    #define PIN_SPI_SCK         12
    #define PIN_SPI_MISO        13
    #define PIN_SPI_MOSI        14
    
    /* PS2 Keyboard */
    #define PIN_KB_DATA         15
    #define PIN_KB_IRQ          16
    
    /* Boot Button */
    #define PIN_BOOT_BUTTON     0

#else /* Default: BOARD_ESP32_DEV */
    
    /* ESP32 Dev Module (original wiring) */
    
    /* OLED Display (I2C) */
    #define DISPLAY_WIDTH       128
    #define DISPLAY_HEIGHT      64
    #define OLED_I2C_ADDR       0x3C
    #define PIN_SDA             21
    #define PIN_SCL             22
    
    /* NRF24 Radio (SPI) */
    #define PIN_RF_CE           27
    #define PIN_RF_CS           26
    #define PIN_SPI_SCK         14
    #define PIN_SPI_MISO        12
    #define PIN_SPI_MOSI        13
    
    /* PS2 Keyboard */
    #define PIN_KB_DATA         32
    #define PIN_KB_IRQ          35
    
    /* Boot Button */
    #define PIN_BOOT_BUTTON     0

#endif

#endif /* HAL_CONFIG_H */
