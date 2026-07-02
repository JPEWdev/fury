/*
 * SPDX-License-Identifier: MIT
 */
#ifndef _RIA_H
#define _RIA_H

#include <stdint.h>

#include "util.h"

#define RIA_IRQ_VSYNC _BV(7)
#define RIA_IRQ_SIGINT _BV(6)

long ria_attr_get(unsigned char id);

#define RIA_GAMEPAD_DPAD_UP _BV(0)
#define RIA_GAMEPAD_DPAD_DOWN _BV(1)
#define RIA_GAMEPAD_DPAD_LEFT _BV(2)
#define RIA_GAMEPAD_DPAD_RIGHT _BV(3)
#define RIA_GAMEPAD_DPAD_SONY _BV(6)
#define RIA_GAMEPAD_DPAD_CONNECTED _BV(7)

#define RIA_GAMEPAD_STICKS_L_UP _BV(0)
#define RIA_GAMEPAD_STICKS_L_DOWN _BV(1)
#define RIA_GAMEPAD_STICKS_L_LEFT _BV(2)
#define RIA_GAMEPAD_STICKS_L_RIGHT _BV(3)
#define RIA_GAMEPAD_STICKS_R_UP _BV(4)
#define RIA_GAMEPAD_STICKS_R_DOWN _BV(5)
#define RIA_GAMEPAD_STICKS_R_LEFT _BV(6)
#define RIA_GAMEPAD_STICKS_R_RIGHT _BV(7)

#define RIA_GAMEPAD_BTN0_A _BV(0)
#define RIA_GAMEPAD_BTN0_CROSS RIA_GAMEPAD_BTN0_A
#define RIA_GAMEPAD_BTN0_B _BV(1)
#define RIA_GAMEPAD_BTN0_CIRCLE RIA_GAMEPAD_BTN0_B
#define RIA_GAMEPAD_BTN0_C _BV(2)
#define RIA_GAMEPAD_BTN0_R_PADDLE RIA_GAMEPAD_BTN0_C
#define RIA_GAMEPAD_BTN0_X _BV(3)
#define RIA_GAMEPAD_BTN0_SQUARE RIA_GAMEPAD_BTN0_X
#define RIA_GAMEPAD_BTN0_Y _BV(4)
#define RIA_GAMEPAD_BTN0_TRIANGLE RIA_GAMEPAD_BTN0_Y
#define RIA_GAMEPAD_BTN0_Z _BV(5)
#define RIA_GAMEPAD_BTN0_L_PADDLE RIA_GAMEPAD_BTN0_Z
#define RIA_GAMEPAD_BTN0_L1 _BV(6)
#define RIA_GAMEPAD_BTN0_R1 _BV(7)

#define RIA_GAMEPAD_BTN1_L2 _BV(0)
#define RIA_GAMEPAD_BTN1_R2 _BV(1)
#define RIA_GAMEPAD_BTN1_SELECT _BV(2)
#define RIA_GAMEPAD_BTN1_BACK RIA_GAMEPAD_BTN1_SELECT
#define RIA_GAMEPAD_BTN1_START _BV(3)
#define RIA_GAMEPAD_BTN1_MENU RIA_GAMEPAD_BTN1_START
#define RIA_GAMEPAD_BTN1_HOME _BV(4)
#define RIA_GAMEPAD_BTN1_L3 _BV(5)
#define RIA_GAMEPAD_BTN1_R3 _BV(6)

#define NUM_GAMEPADS (4)

typedef struct {
    uint8_t dpad;
    uint8_t sticks;
    uint8_t btn0;
    uint8_t btn1;
    int8_t lx;
    int8_t ly;
    int8_t rx;
    int8_t ry;
    uint8_t l2;
    uint8_t r2;
} ria_gamepad_t[NUM_GAMEPADS];

typedef struct {
    unsigned int freq;
    unsigned char duty;
    unsigned char vol_attack;
    unsigned char vol_decay;
    unsigned char wave_release;
    unsigned char pan_gate;
    unsigned char unused;
} ria_psg_t[8];

#endif
