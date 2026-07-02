/*
 * SPDX-License-Identifier: MIT
 */
#ifndef _PALETTE_H
#define _PALETTE_H

#include <stdint.h>

#define INV_PALETTE_HANDLE (0xFF)

typedef uint16_t xram_addr_t;

typedef uint8_t palette_handle_t;

xram_addr_t palette_get_xram_addr(palette_handle_t h);
void palette_ref(palette_handle_t h);
void palette_unref(palette_handle_t h);
palette_handle_t palette_load(char const* name);

#endif
