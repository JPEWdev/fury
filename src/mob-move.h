/*
 * SPDX-License-Identifier: MIT
 */
#ifndef MOB_MOVE_H
#define MOB_MOVE_H

#include "util.h"

typedef uint8_t map_handle_t;

enum move_direction : uint8_t {
    MOVE_NORTH = _BV(0),
    MOVE_SOUTH = _BV(1),
    MOVE_EAST = _BV(2),
    MOVE_WEST = _BV(3),
    MOVE_NORTHEAST = _BV(4),
    MOVE_SOUTHEAST = _BV(5),
    MOVE_NORTHWEST = _BV(6),
    MOVE_SOUTHWEST = _BV(7),
};

#define MOVE_CARDINAL (MOVE_NORTH | MOVE_SOUTH | MOVE_EAST | MOVE_WEST)

#define MOVE_DIAGONAL \
    (MOVE_NORTHEAST | MOVE_NORTHWEST | MOVE_SOUTHEAST | MOVE_SOUTHWEST)

#define MOVE_ALL (MOVE_CARDINAL | MOVE_DIAGONAL)

enum move_direction mob_move_available(map_handle_t map, uint8_t tile_x,
                                       uint8_t tile_y,
                                       enum move_direction mask);

#endif
