#include "keyboard.h"

#include <rp6502.h>

#include "xram.h"

bool key_any_pressed(void) { return !key_is_pressed(0); }

bool key_is_pressed(uint8_t code) {
    RIA.addr0 = XRAM_ADDR(keyboard[code >> 3]);
    uint8_t k = RIA.rw0;
    if (k & _BV(code & 0x07)) {
        return true;
    }
    return false;
}

