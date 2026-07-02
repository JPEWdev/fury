/*
 * SPDX-License-Identifier: MIT
 */

#ifndef _GAMEPAD_H
#define _GAMEPAD_H

#include <stdint.h>

void gamepad_init(void);
void gamepad_update(void);

uint8_t gamepad_get_dpad(uint8_t idx);
uint8_t gamepad_get_stick(uint8_t idx);
uint8_t gamepad_get_btn0(uint8_t idx);
uint8_t gamepad_get_btn1(uint8_t idx);

#endif
