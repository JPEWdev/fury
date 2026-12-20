/*
 * SPDX-License-Identifier: MIT
 */

#include <stdlib.h>

#include "image-loader.h"
#include "map.h"
#include "mob-handlers.h"
#include "mob-move.h"
#include "mob-simple-health.h"
#include "mob-simple-sprite.h"
#include "player.h"
#include "sprites.h"

#define SKELETON_HEALTH (3)

static const char* const image_name = "ROM:skeleton";

static const struct bb8 skeleton_bb = {
    .north = 2,
    .west = 2,
    .south = 14,
    .east = 14,
};

void mob_skeleton_init(void) {}

bool mob_skeleton_on_create(mob_handle_t h,
                            struct mob_create_args const* args) {
    mob_simple_health_create(h, SKELETON_HEALTH);

    if (!mob_simple_sprite_create(h, image_name, 20)) {
        goto fail;
    }

    {
        map_handle_t const map = mob_get_map_handle(h);
        int16_t x = map_tile_x_center(map, args->tile_x);
        int16_t y = map_tile_y_center(map, args->tile_y);
        mob_set_position(h, x, y);
        mob_set_target(h, x, y);
        mob_set_speed(h, 1, 3);
    }

    mob_set_bb(h, &skeleton_bb);

    return true;

fail:
    return false;
}

void mob_skeleton_on_arrived(mob_handle_t h) {
    map_handle_t const map = mob_get_map_handle(h);
    uint8_t const tile_x = mob_get_map_tile_x(h);
    uint8_t const tile_y = mob_get_map_tile_y(h);

    if (mob_simple_health_get_health(h) == 0) {
        struct mob_create_args const args = {
            .tile_x = tile_x,
            .tile_y = tile_y,
        };

        mob_destroy(h);
        switch (rand() & 0x3) {
            case 0:
            case 1: {
                mob_create(MOB_HEART, map, &args);
                break;
            }
            case 2:
                mob_create(MOB_COIN, map, &args);
                break;
        }
        return;
    }

    uint8_t const player_tile_x = player_get_tile_x();
    uint8_t const player_tile_y = player_get_tile_y();

    uint8_t dir_mask = mob_move_available(map, tile_x, tile_y, MOVE_CARDINAL);
    if (!dir_mask) {
        return;
    }

    uint8_t target_tile_x = tile_x;
    uint8_t target_tile_y = tile_y;
    while (target_tile_x == tile_x && target_tile_y == tile_y) {
        uint8_t r = rand();
        switch (r & 0x7) {
            case NORTH:
                if (dir_mask & MOVE_NORTH) {
                    if (tile_y > 0) {
                        target_tile_y = tile_y - 1;
                    }
                }
                break;

            case SOUTH:
                if (dir_mask & MOVE_SOUTH) {
                    if (tile_y < map_get_height_tile(map) - 1) {
                        target_tile_y = tile_y + 1;
                    }
                }
                break;

            case EAST:
                if (dir_mask & MOVE_EAST) {
                    if (tile_x < map_get_width_tile(map) - 1) {
                        target_tile_x = tile_x + 1;
                    }
                }
                break;

            case WEST:
                if (dir_mask & MOVE_WEST) {
                    if (tile_x > 0) {
                        target_tile_x = tile_x - 1;
                    }
                }
                break;

            default: {
                if (tile_x < player_tile_x && (dir_mask & MOVE_EAST)) {
                    target_tile_x = tile_x + 1;
                    break;
                }

                if (tile_x > player_tile_x && (dir_mask & MOVE_WEST)) {
                    target_tile_x = tile_x - 1;
                    break;
                }

                if (tile_y < player_tile_y && (dir_mask & MOVE_SOUTH)) {
                    target_tile_y = tile_y + 1;
                    break;
                }

                if (tile_y > player_tile_y && (dir_mask & MOVE_NORTH)) {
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

void mob_skeleton_on_process(mob_handle_t h) {}

void mob_skeleton_on_player_collision(mob_handle_t h) {
    player_damage_from(1, mob_get_map_x(h), mob_get_map_y(h));
}

void mob_skeleton_on_weapon_collision(mob_handle_t h) {
    mob_simple_health_damage(h, player_get_weapon_damage());
    mob_push(h,
             player_weapon_push_direction(mob_get_map_x(h), mob_get_map_y(h)),
             30, 2);
    player_stop_attack();
}
