/*
 * PS2 Keyboard + Button Input Driver Header
 */

#ifndef DRV_INPUT_PS2_H
#define DRV_INPUT_PS2_H

#include "../hal/hal_input.h"

/* Get the PS2 + Button input driver for registration */
const InputDriver* get_ps2_input_driver(void);

#endif /* DRV_INPUT_PS2_H */
