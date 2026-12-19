/*
 * SPDX-License-Identifier: MIT
 */

#include "mob-handlers.h"
#include "mob-simple-sprite.h"

static const char* const image_name = "ROM:coin";

static const struct bb8 coin_bb = {
    .north = 2,
    .west = 3,
    .south = 12,
    .east = 11,
};

void mob_coin_init(void) {}

bool mob_coin_on_create(mob_handle_t h, map_handle_t map,
                        struct mob_create_args const* args) {
    if (!mob_simple_sprite_create(h, image_name, 10)) {
        return false;
    }

    mob_set_bb(h, &coin_bb);
    return true;
}

void mob_coin_on_destroy(mob_handle_t h) {}

void mob_coin_on_arrived(mob_handle_t h, map_handle_t map) {}

void mob_coin_on_process(mob_handle_t h, map_handle_t map) {}

void mob_coin_on_player_collision(mob_handle_t h) { mob_destroy(h); }

void mob_coin_on_weapon_collision(mob_handle_t h) { mob_destroy(h); }

