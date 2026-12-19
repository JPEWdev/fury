/*
 * SPDX-License-Identifier: MIT
 */
#ifndef _SKELETON_H
#define _SKELETON_H

#include "mobs.h"

typedef uint8_t map_handle_t;

mob_handle_t SKELETON_create(map_handle_t map, uint8_t tile_x, uint8_t tile_y);

void SKELETON_on_arrived(mob_handle_t h, map_handle_t map);
void SKELETON_on_destroy(mob_handle_t h);

#endif
