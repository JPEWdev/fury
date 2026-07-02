/*
 * SPDX-License-Identifier: MIT
 */
#ifndef _KEYBOARD_H
#define _KEYBOARD_H

#include <stdbool.h>
#include <stdint.h>

bool key_any_pressed(void);
bool key_is_pressed(uint8_t code);

#endif
