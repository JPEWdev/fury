/*
 * SPDX-License-Identifier: MIT
 */

#include <stdlib.h>

#include "image-loader.h"
#include "map.h"
#include "mob-handlers.h"
#include "mob-simple-sprite.h"
#include "player.h"
#include "sprites.h"

static const char* const image_name = "ROM:skeleton";

void mob_skeleton_init(void) {}

bool mob_skeleton_on_create(mob_handle_t h, map_handle_t map,
                            struct mob_create_args const* args) {
    if (!mob_simple_sprite_create(h, image_name, 20)) {
        goto fail;
    }

    {
        int16_t x = map_tile_x_center(map, args->tile_x);
        int16_t y = map_tile_y_center(map, args->tile_y);
        mob_set_position(h, x, y);
        mob_set_target(h, x, y);
        mob_set_speed(h, 1, 3);
    }

    return true;

fail:
    return false;
}

void mob_skeleton_on_arrived(mob_handle_t h, map_handle_t map) {
    uint8_t const tile_x = map_x_to_tile_x(map, mob_get_map_x(h));
    uint8_t const tile_y = map_y_to_tile_y(map, mob_get_map_y(h));

    uint8_t const player_tile_x = player_get_tile_x();
    uint8_t const player_tile_y = player_get_tile_y();

    if (tile_x == player_tile_x && tile_y == player_tile_y) {
        return;
    }

    uint8_t dir_mask = 0;
    if (tile_y > 0 && map_is_passable(map, tile_x, tile_y - 1)) {
        dir_mask |= _BV(NORTH);
    }

    if (tile_y < map_get_height_tile(map) - 1 &&
        map_is_passable(map, tile_x, tile_y + 1)) {
        dir_mask |= _BV(SOUTH);
    }

    if (tile_x > 0 && map_is_passable(map, tile_x - 1, tile_y)) {
        dir_mask |= _BV(WEST);
    }

    if (tile_x < map_get_width_tile(map) - 1 &&
        map_is_passable(map, tile_x + 1, tile_y)) {
        dir_mask |= _BV(EAST);
    }

    if (!dir_mask) {
        return;
    }

    uint8_t target_tile_x = tile_x;
    uint8_t target_tile_y = tile_y;
    while (target_tile_x == tile_x && target_tile_y == tile_y) {
        uint8_t r = rand();
        switch (r & 0xF) {
            case NORTH:
                if (dir_mask & _BV(NORTH)) {
                    if (tile_y > 0) {
                        target_tile_y = tile_y - 1;
                    }
                }
                break;

            case SOUTH:
                if (dir_mask & _BV(SOUTH)) {
                    if (tile_y < map_get_height_tile(map) - 1) {
                        target_tile_y = tile_y + 1;
                    }
                }
                break;

            case EAST:
                if (dir_mask & _BV(EAST)) {
                    if (tile_x < map_get_width_tile(map) - 1) {
                        target_tile_x = tile_x + 1;
                    }
                }
                break;

            case WEST:
                if (dir_mask & _BV(WEST)) {
                    if (tile_x > 0) {
                        target_tile_x = tile_x - 1;
                    }
                }
                break;

            default: {
                if (tile_x < player_tile_x && (dir_mask & _BV(EAST))) {
                    target_tile_x = tile_x + 1;
                    break;
                }

                if (tile_x > player_tile_x && (dir_mask & _BV(WEST))) {
                    target_tile_x = tile_x - 1;
                    break;
                }

                if (tile_y < player_tile_y && (dir_mask & _BV(SOUTH))) {
                    target_tile_y = tile_y + 1;
                    break;
                }

                if (tile_y > player_tile_y && (dir_mask & _BV(NORTH))) {
                    target_tile_y = tile_y - 1;
                    break;
                }
            }
        }
    }

    mob_set_target(h, map_tile_x_center(map, target_tile_x),
                   map_tile_y_center(map, target_tile_y));
}

void mob_skeleton_on_destroy(mob_handle_t h) {}
