# NRF24 Communicator

A peer-to-peer wireless text messaging device using ESP32.

**Hardware:** ESP32 + NRF24L01+ + SSD1306 OLED + PS/2 Keyboard

---

## Features

- **Wireless Messaging**: Send and receive text messages via NRF24L01+ radio
- **OLED Display**: Real-time inbox, message composition, and status
- **PS/2 Keyboard**: Full text input and navigation
- **Boot Button Actions**: Quick ping (short press), read inbox (long press)
- **Persistent Settings**: Device address saved to flash, survives reboots
- **Hardware Abstraction Layer (HAL)**: Swap radio, display, or input hardware without changing application code

---

## Architecture

This project uses a **Hardware Abstraction Layer (HAL)** to decouple application logic from hardware specifics.

```
src/
├── main.cpp              # Application logic (hardware-independent)
├── main.h                # App types: Message, AppState, constants
│
├── hal/                  # Hardware Abstraction Layer
│   ├── hal_config.h      # Pin definitions per board
│   ├── hal_core.cpp      # Dispatcher (routes API calls to drivers)
│   ├── hal_radio.h       # Radio interface
│   ├── hal_display.h     # Display interface
│   ├── hal_input.h       # Input interface
│   └── hal_storage.h     # Persistent storage interface
│
└── drivers/              # Hardware-specific implementations
    ├── drv_radio_nrf24.cpp/.h      # NRF24L01+ driver
    ├── drv_display_ssd1306.cpp/.h  # SSD1306 OLED driver
    ├── drv_input_ps2.cpp/.h        # PS2 keyboard + button driver
    └── drv_storage_esp32.cpp/.h    # ESP32 NVS flash storage driver
```

### Swapping Hardware

To use different hardware, create a new driver implementing the HAL interface and register it in `setup()`:

```cpp
// In main.cpp setup():
radio_register(get_nrf24_driver());       // or get_lora_driver()
display_register(get_ssd1306_driver());   // or get_st7735_driver()
input_register(get_ps2_input_driver());   // or get_matrix_keypad_driver()
storage_register(get_esp32_storage_driver()); // or get_eeprom_driver()
```

---

## Hardware Requirements

| Component | Model | Notes |
|-----------|-------|-------|
| MCU | ESP32 Dev Module | [AliExpress](https://a.aliexpress.com/_onQbULZ) |
| Radio | NRF24L01+ | [AliExpress](https://a.aliexpress.com/_opL6Zzp) |
| Display | SSD1306 128x64 OLED | I2C, optional |
| Keyboard | PS/2 Keyboard | Optional |
| Button | Boot button (GPIO 0) | Built into most ESP32 dev boards |

---

## Pinout (ESP32 Dev Module)

### NRF24L01+ Radio (SPI)

| NRF24 Pin | ESP32 Pin | Description |
|-----------|-----------|-------------|
| VCC | 3.3V | Power (3.3V only!) |
| GND | GND | Ground |
| CE | GPIO 27 | Chip Enable |
| CSN | GPIO 26 | Chip Select |
| SCK | GPIO 14 | SPI Clock |
| MOSI | GPIO 13 | Master Out |
| MISO | GPIO 12 | Master In |

### SSD1306 OLED Display (I2C)

| OLED Pin | ESP32 Pin | Description |
|----------|-----------|-------------|
| VCC | 3.3V | Power |
| GND | GND | Ground |
| SCL | GPIO 22 | I2C Clock |
| SDA | GPIO 21 | I2C Data |

### PS/2 Keyboard

| PS/2 Pin | ESP32 Pin | Description |
|----------|-----------|-------------|
| Data | GPIO 32 | Data Line |
| Clock | GPIO 35 | Clock Line (IRQ) |
| VCC | 5V | Power |
| GND | GND | Ground |

> **Note:** Pin definitions are in `src/hal/hal_config.h`. For different boards, add a new `#elif` block.

---

## Installation

### Using PlatformIO (Recommended)

```bash
git clone https://github.com/lahirunirmalx/NRF24Communicator.git
cd NRF24Communicator
pio run
pio run --target upload
```

### Dependencies

Managed automatically by PlatformIO. See `platformio.ini`:

- `nrf24/RF24`
- `adafruit/Adafruit SSD1306`
- `adafruit/Adafruit GFX Library`
- `mathertel/OneButton`
- `lahirunirmalx/PS2Keyboard` (custom fork)

---

## Usage

### Key Bindings

| Key | Action |
|-----|--------|
| **Enter** | Confirm / advance state |
| **Esc** | Return to home screen |
| **Tab** | Open settings menu (from home) |
| **Up/Down** | Navigate inbox / menu |
| **Page Up/Down** | Increment/decrement address |
| **Delete** | Backspace in text entry |
| **Any printable** | Type character |

### Boot Button

| Action | Result |
|--------|--------|
| Short press | Send PING to address 00001 |
| Long press | Open first inbox message (or PING if empty) |

### Application States

| State | Description |
|-------|-------------|
| HOME | Inbox list with unread markers (*) |
| WRITE_ADDRESS | Enter 5-digit destination address |
| WRITE_MESSAGE | Compose message text |
| SEND_MESSAGE | Transmit message |
| READ_MESSAGE | View selected message |
| SEND_SUCCESS/FAILED | Transmission result (auto-returns) |
| SETTINGS | Settings menu (Tab from home) |
| SET_MY_ADDRESS | Change device's own address |

### Settings Menu

Press **Tab** from the home screen to access settings:

- **Set My Address**: Change your device's 5-digit address
  - Use PgUp/PgDn to increment/decrement
  - Or type a new address directly
  - Address is saved to flash and persists across reboots
- **Back to Home**: Return to inbox

---

## Screen Examples

**Home Screen (Inbox):**
```
[Node] 00001 [ch] 1
[===============] 03
[00002] Hello Wo *
[00003] Hi there
[00004] Test msg *
```

**Write Address:**
```
[Node] 00001 [ch] 1
[===============] 03
Enter Address:
  00003
```

**Write Message:**
```
[Node] 00003 [ch] 1
[===============] 12
Hello world!
```

**Send Success:**
```
[Node] 00003 [ch] 1
[===============] 03
SENT
```

**Settings Menu:**
```
=== SETTINGS ===

> Set My Address
  Back to Home

Current: 00001
[Flash: Available]
```

**Set My Address:**
```
SET MY ADDRESS
(5 digits, 0-9)

New Address:
  00042

PgUp/PgDn: +/-  ESC: Cancel
```

---

## Adding New Hardware Drivers

### Example: LoRa Radio

1. Create `src/drivers/drv_radio_lora.cpp`:

```cpp
#include "../hal/hal_radio.h"
#include <LoRa.h>

static bool lora_init(void) {
    return LoRa.begin(915E6);
}

static bool lora_send(const uint8_t *addr, const void *data, size_t len) {
    LoRa.beginPacket();
    LoRa.write((uint8_t*)data, len);
    return LoRa.endPacket();
}

// ... implement other functions ...

const RadioDriver lora_driver = {
    .name = "LoRa",
    .init = lora_init,
    .send = lora_send,
    // ...
};

const RadioDriver* get_lora_driver(void) {
    return &lora_driver;
}
```

2. Create header `src/drivers/drv_radio_lora.h`

3. In `main.cpp`:
```cpp
#include "drivers/drv_radio_lora.h"

void setup() {
    radio_register(get_lora_driver());  // Instead of NRF24
    // ...
}
```

### Supporting New Board Pinouts

In `src/hal/hal_config.h`:

```c
#if defined(BOARD_ESP32_S3)
    #define PIN_RF_CE   10
    #define PIN_RF_CS   11
    // ...
#elif defined(BOARD_CUSTOM)
    #define PIN_RF_CE   4
    #define PIN_RF_CS   5
    // ...
#endif
```

Then in `platformio.ini`:
```ini
build_flags = -DBOARD_ESP32_S3
```

---

## Build Info

```
RAM:   7.1% (23KB / 320KB)
Flash: 24.2% (317KB / 1.3MB)
```

### Persistent Storage

The device uses ESP32's Non-Volatile Storage (NVS) to save settings:

- **Device address** is saved to flash when changed via Settings
- On boot, the saved address is loaded automatically
- If no saved address exists, the default `00001` is used
- Flash storage uses wear leveling for longevity

Storage is optional - if unavailable, the device works but settings don't persist.

---

## License

MIT License - See [LICENSE](LICENSE)

---

## Contributing

1. Fork the repository
2. Create a feature branch
3. Implement changes with tests
4. Submit a pull request

Issues and feature requests welcome!
