/*
 * SPDX-License-Identifier: MIT
 */

#include "mob-simple-sprite.h"

#include "image-loader.h"
#include "mobs.h"
#include "sprites.h"

static sprite_handle_t mob_simple_sprite[NUM_MOBS];

void mob_simple_sprite_init(void) {
    for (uint8_t i = 0; i < NUM_MOBS; i++) {
        mob_simple_sprite[i] = SPRITE_HANDLE_INV;
    }
}

bool mob_simple_sprite_create(mob_handle_t h, char const* image_name,
                              uint16_t animation_speed) {
    image_handle_t image_handle = -1;

    image_handle = image_load(image_name, IMAGE_MODE_SPRITE);
    if (image_handle < 0) {
        goto fail;
    }

    mob_simple_sprite[h] = sprite_create(1);
    if (mob_simple_sprite[h] == SPRITE_HANDLE_INV) {
        goto fail;
    }

    sprite_set_image(mob_simple_sprite[h], image_handle, true);
    sprite_set_animation_speed(mob_simple_sprite[h], animation_speed);

    {
        uint8_t width = image_get_width(image_handle);
        uint8_t height = image_get_height(image_handle);

        mob_set_sprite(h, mob_simple_sprite[h], -(width / 2), -(height / 2));
    }

    image_unref(image_handle);
    return true;

fail:
    image_unref(image_handle);
    sprite_destroy(mob_simple_sprite[h]);
    return false;
}

void mob_simple_sprite_destroy(mob_handle_t h) {
    if (h == MOB_HANDLE_INV) {
        return;
    }
    sprite_destroy(mob_simple_sprite[h]);
    mob_simple_sprite[h] = SPRITE_HANDLE_INV;
}

