/*
 * SPDX-License-Identifier: MIT
 */

#include "image-loader.h"
#include "map.h"
#include "mob-handlers.h"
#include "mob-simple-sprite.h"
#include "player.h"
#include "sprites.h"

static const char* const image_name = "ROM:skeleton";

mob_handle_t mob_skeleton_create(map_handle_t map, uint8_t tile_x,
                                 uint8_t tile_y) {
    mob_handle_t h = MOB_HANDLE_INV;

    h = mob_create(MOB_SKELETON);
    if (h == MOB_HANDLE_INV) {
        goto fail;
    }

    if (!mob_simple_sprite_create(h, image_name, 20)) {
        goto fail;
    }

    {
        int16_t x = map_tile_x_center(map, tile_x);
        int16_t y = map_tile_y_center(map, tile_y);
        mob_set_position(h, x, y);
        mob_set_target(h, x, y);
        mob_set_speed(h, 1, 3);
    }

    return h;

fail:
    mob_simple_sprite_destroy(h);
    mob_destroy(h);
    return MOB_HANDLE_INV;
}

void mob_skeleton_on_arrived(mob_handle_t h, map_handle_t map) {
    uint8_t tile_x = map_x_to_tile_x(map, mob_get_map_x(h));
    uint8_t tile_y = map_y_to_tile_y(map, mob_get_map_y(h));

    uint8_t player_tile_x = map_x_to_tile_x(map, player_get_center_map_x());
    uint8_t player_tile_y = map_y_to_tile_y(map, player_get_center_map_y());

    int16_t x;
    if (tile_x < player_tile_x) {
        x = map_tile_x_center(map, tile_x + 1);
    } else if (tile_x > player_tile_x) {
        x = map_tile_y_center(map, tile_x - 1);
    } else {
        x = map_tile_x_center(map, tile_x);
    }

    int16_t y;
    if (tile_y < player_tile_y) {
        y = map_tile_y_center(map, tile_y + 1);
    } else if (tile_y > player_tile_y) {
        y = map_tile_y_center(map, tile_y - 1);
    } else {
        y = map_tile_y_center(map, tile_y);
    }

    mob_set_target(h, x, y);
}

void mob_skeleton_on_destroy(mob_handle_t h) { mob_simple_sprite_destroy(h); }
