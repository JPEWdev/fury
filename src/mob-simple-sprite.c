/*
 * SPDX-License-Identifier: MIT
 */

#include "mob-simple-sprite.h"

#include "image-loader.h"
#include "mobs.h"
#include "sprites.h"

#define SPRITE_LAYER (0)

bool mob_simple_sprite_create(mob_handle_t h, char const* image_name,
                              uint16_t animation_speed) {
    image_handle_t image_handle = -1;
    sprite_handle_t sprite_handle = SPRITE_HANDLE_INV;
    bool result = true;

    image_handle = image_load(image_name, IMAGE_MODE_SPRITE);
    if (image_handle < 0) {
        result = false;
        goto done;
    }

    sprite_handle = sprite_create(SPRITE_LAYER);
    if (sprite_handle == SPRITE_HANDLE_INV) {
        result = false;
        goto done;
    }

    sprite_set_image(sprite_handle, image_handle, true);
    sprite_set_animation_speed(sprite_handle, animation_speed);

    {
        uint8_t width = image_get_width(image_handle);
        uint8_t height = image_get_height(image_handle);

        mob_set_sprite(h, sprite_handle, -(width / 2), -(height / 2));
    }

done:
    image_unref(image_handle);
    sprite_unref(sprite_handle);
    return result;
}
