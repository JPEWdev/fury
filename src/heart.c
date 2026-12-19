/*
 * SPDX-License-Identifier: MIT
 */

#include "mob-handlers.h"
#include "mob-simple-sprite.h"
#include "player.h"

static const char* const image_name = "ROM:heart";

static const struct bb8 heart_bb = {
    .north = 3,
    .west = 3,
    .south = 13,
    .east = 13,
};

void mob_heart_init(void) {}

bool mob_heart_on_create(mob_handle_t h, map_handle_t map,
                         struct mob_create_args const* args) {
    if (!mob_simple_sprite_create(h, image_name, 40)) {
        return false;
    }

    mob_set_bb(h, &heart_bb);
    return true;
}

void mob_heart_on_destroy(mob_handle_t h) {}

void mob_heart_on_arrived(mob_handle_t h, map_handle_t map) {}

void mob_heart_on_process(mob_handle_t h, map_handle_t map) {}

void mob_heart_on_player_collision(mob_handle_t h) {
    player_heal(2);
    mob_destroy(h);
}

void mob_heart_on_weapon_collision(mob_handle_t h) {
    player_heal(2);
    mob_destroy(h);
}

