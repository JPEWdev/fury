/*
 * SPDX-License-Identifier: MIT
 */

#include "gamepad.h"

#include "ria.h"
#include "xram.h"

static uint8_t gamepad_dpad[NUM_GAMEPADS];
static uint8_t gamepad_sticks[NUM_GAMEPADS];
static uint8_t gamepad_btn0[NUM_GAMEPADS];
static uint8_t gamepad_btn1[NUM_GAMEPADS];

void gamepad_init(void) { xreg_ria_gamepad(XRAM_ADDR(gamepads)); }

void gamepad_update(void) {
    RIA.step0 = sizeof(ria_gamepad_t[0]);

    RIA.addr0 = XRAM_ADDR(gamepads[0].dpad);
    for (uint8_t i = 0; i < NUM_GAMEPADS; i++) {
        gamepad_dpad[i] = RIA.rw0;
    }

    RIA.addr0 = XRAM_ADDR(gamepads[0].sticks);
    for (uint8_t i = 0; i < NUM_GAMEPADS; i++) {
        gamepad_sticks[i] = RIA.rw0;
    }

    RIA.addr0 = XRAM_ADDR(gamepads[0].btn0);
    for (uint8_t i = 0; i < NUM_GAMEPADS; i++) {
        gamepad_btn0[i] = RIA.rw0;
    }

    RIA.addr0 = XRAM_ADDR(gamepads[0].btn1);
    for (uint8_t i = 0; i < NUM_GAMEPADS; i++) {
        gamepad_btn1[i] = RIA.rw0;
    }
}

uint8_t gamepad_get_dpad(uint8_t idx) { return gamepad_dpad[idx]; }

uint8_t gamepad_get_stick(uint8_t idx) { return gamepad_sticks[idx]; }

uint8_t gamepad_get_btn0(uint8_t idx) { return gamepad_btn0[idx]; }

uint8_t gamepad_get_btn1(uint8_t idx) { return gamepad_btn1[idx]; }

