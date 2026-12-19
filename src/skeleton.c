/*
 * SPDX-License-Identifier: MIT
 */

#include "skeleton.h"

#include "image-loader.h"
#include "map.h"
#include "player.h"
#include "sprites.h"

static const char* const image_name = "ROM:skeleton";

static sprite_handle_t skeleton_sprite[NUM_MOBS];

mob_handle_t SKELETON_create(map_handle_t map, uint8_t tile_x, uint8_t tile_y) {
    image_handle_t image_handle = -1;
    mob_handle_t h = MOB_HANDLE_INV;

    image_handle = image_load(image_name, IMAGE_MODE_SPRITE);
    if (image_handle < 0) {
        goto fail;
    }

    h = mob_create(MOB_SKELETON);
    if (h == MOB_HANDLE_INV) {
        goto fail;
    }

    skeleton_sprite[h] = sprite_create(1);
    if (skeleton_sprite[h] == SPRITE_HANDLE_INV) {
        goto fail;
    }

    sprite_set_image(skeleton_sprite[h], image_handle, true);
    sprite_set_animation_speed(skeleton_sprite[h], 20);

    {
        uint8_t width = image_get_width(image_handle);
        uint8_t height = image_get_height(image_handle);

        mob_set_sprite(h, skeleton_sprite[h], -(width / 2), -(height / 2));
    }

    {
        int16_t x = map_tile_x_center(map, tile_x);
        int16_t y = map_tile_y_center(map, tile_y);
        mob_set_position(h, x, y);
        mob_set_target(h, x, y);
        mob_set_speed(h, 1, 3);
    }

done:
    image_unref(image_handle);
    return h;

fail:
    if (h != MOB_HANDLE_INV) {
        sprite_destroy(skeleton_sprite[h]);
        mob_destroy(h);
    }
    goto done;
}

void SKELETON_on_arrived(mob_handle_t h, map_handle_t map) {
    uint8_t tile_x = map_x_to_tile_x(map, mob_get_map_x(h));
    uint8_t tile_y = map_y_to_tile_y(map, mob_get_map_y(h));

    uint8_t player_tile_x = map_x_to_tile_x(map, player_get_map_x());
    uint8_t player_tile_y = map_y_to_tile_y(map, player_get_map_y());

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

void SKELETON_on_destroy(mob_handle_t h) {
    if (h == MOB_HANDLE_INV) {
        return;
    }
    sprite_destroy(skeleton_sprite[h]);
    skeleton_sprite[h] = SPRITE_HANDLE_INV;
}
