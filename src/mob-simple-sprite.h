/*
 * SPDX-License-Identifier: MIT
 */

#ifndef MOB_SIMPLE_SPRITE_H
#define MOB_SIMPLE_SPRITE_H

#include <stdbool.h>
#include <stdint.h>

typedef int8_t mob_handle_t;

bool mob_simple_sprite_create(mob_handle_t h, char const* image_name,
                              uint16_t animation_speed);

void mob_simple_sprite_destroy(mob_handle_t h);

#endif

