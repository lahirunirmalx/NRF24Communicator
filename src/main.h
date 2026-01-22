/*
 * NRF24 Communicator - Main Header
 * 
 * Application-level types and constants.
 * Hardware specifics are in hal/hal_config.h
 */

#ifndef __MAIN_H__
#define __MAIN_H__

#include <cstdint>
#include <cstring>

/*
 * Application Constants
 */
#define BUFFER_SIZE         32
#define MAX_MESSAGES        15
#define MAX_STRING_LENGTH   BUFFER_SIZE
#define ADDRESS_LENGTH      5
#define HOME_SCREEN_SIZE    4
#define TOP_MENU_PAD        2

/* Default communication address - 5 printable ASCII chars */
#define DEFAULT_ADDRESS     "00001"

/* Storage keys for persistent data */
#define STORAGE_KEY_MY_ADDRESS  "my_addr"

/*
 * Message Structure
 * 
 * This is what goes over the wire.
 * Total size: 6 + 32 + 1 + padding = ~40 bytes
 */
struct Message {
    uint8_t address[6];
    char text[MAX_STRING_LENGTH];
    bool isRead;

    Message() : isRead(false) {
        memset(address, 0, sizeof(address));
        memset(text, 0, sizeof(text));
    }

    Message(const uint8_t addr[6], const char *msg) : isRead(false) {
        memset(address, 0, sizeof(address));
        memset(text, 0, sizeof(text));
        
        if (addr) {
            memcpy(address, addr, 6);
        }
        if (msg) {
            strncpy(text, msg, MAX_STRING_LENGTH - 1);
            text[MAX_STRING_LENGTH - 1] = '\0';
        }
    }
};

/*
 * Application State Machine
 */
typedef enum {
    STATE_INIT = 0,
    STATE_HOME,
    STATE_NEW_MESSAGE,
    STATE_READ_MESSAGE,
    STATE_WRITE_ADDRESS,
    STATE_SET_ADDRESS,
    STATE_WRITE_MESSAGE,
    STATE_SEND_MESSAGE,
    STATE_SEND_SUCCESS,
    STATE_SEND_FAILED,
    STATE_SETTINGS,             /* Settings menu */
    STATE_SET_MY_ADDRESS,       /* Enter new device address */
    STATE_SAVE_MY_ADDRESS,      /* Save address to flash */
    STATE_ERROR
} AppState;

/*
 * Message Handling
 */
void storeMessage(const Message &msg);
bool getMessage(size_t index, Message *out);
void markMessageRead(size_t index);
size_t getInboxSize(void);
void clearInbox(void);

/*
 * Address Utilities
 */
void addressToString(const uint8_t *address, char *output, size_t output_size);
bool stringToAddress(const char *input, size_t input_len, uint8_t *address);
void addressUp(char *addr_buf, size_t buf_size);
void addressDown(char *addr_buf, size_t buf_size);

/*
 * UI Helpers
 */
void trimString(char *dest, size_t dest_size, const char *src, size_t max_chars);
void getBarString(char *dest, size_t dest_size, uint32_t length);

#endif /* __MAIN_H__ */
