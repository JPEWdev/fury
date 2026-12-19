/*
 * SPDX-License-Identifier: MIT
 */
#include "mob-move.h"

#include "map.h"

enum move_direction mob_move_available(map_handle_t map, uint8_t tile_x,
                                       uint8_t tile_y,
                                       enum move_direction mask) {
    bool const can_north = tile_y > 0;
    bool const can_south = tile_y < map_get_height_tile(map) - 1;
    bool const can_west = tile_x > 0;
    bool const can_east = tile_x < map_get_width_tile(map) - 1;
    uint8_t const north_tile_y = tile_y - 1;
    uint8_t const south_tile_y = tile_y + 1;
    uint8_t const west_tile_x = tile_x - 1;
    uint8_t const east_tile_x = tile_x + 1;

    uint8_t result = 0;
    if (mask & MOVE_NORTH) {
        if (can_north && map_is_passable(map, tile_x, north_tile_y)) {
            result |= MOVE_NORTH;
        }
    }

    if (mask & MOVE_SOUTH) {
        if (can_south && map_is_passable(map, tile_x, south_tile_y)) {
            result |= MOVE_SOUTH;
        }
    }

    if (mask & MOVE_WEST) {
        if (can_west && map_is_passable(map, west_tile_x, tile_y)) {
            result |= MOVE_WEST;
        }
    }

    if (mask & MOVE_EAST) {
        if (can_east && map_is_passable(map, east_tile_x, tile_y)) {
            result |= MOVE_EAST;
        }
    }

    if (mask & MOVE_NORTHWEST) {
        if (can_north && can_west &&
            map_is_passable(map, west_tile_x, north_tile_y)) {
            result |= MOVE_NORTHWEST;
        }
    }

    if (mask & MOVE_NORTHEAST) {
        if (can_north && can_east &&
            map_is_passable(map, east_tile_x, north_tile_y)) {
            result |= MOVE_NORTHEAST;
        }
    }

    if (mask & MOVE_SOUTHWEST) {
        if (can_south && can_west &&
            map_is_passable(map, west_tile_x, south_tile_y)) {
            result |= MOVE_SOUTHWEST;
        }
    }

    if (mask & MOVE_SOUTHEAST) {
        if (can_south && can_west &&
            map_is_passable(map, east_tile_x, south_tile_y)) {
            result |= MOVE_SOUTHEAST;
        }
    }

    return result;
}

