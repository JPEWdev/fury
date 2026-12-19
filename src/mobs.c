/*
 * SPDX-License-Identifier: MIT
 */

#include "mobs.h"

#include <rp6502.h>

#include "map.h"
#include "mob-types.h"
#include "player.h"
#include "sprites.h"
#include "util.h"

#define FLAG_HAS_BB _BV(0)
#define FLAG_TRIGGER_ARRIVED _BV(1)

static uint8_t mob_type[NUM_MOBS];
static sprite_handle_t mob_sprite[NUM_MOBS];
static int8_t mob_sprite_offset_x[NUM_MOBS];
static int8_t mob_sprite_offset_y[NUM_MOBS];
static int16_t mob_map_x[NUM_MOBS];
static int16_t mob_map_y[NUM_MOBS];
static int16_t mob_map_target_x[NUM_MOBS];
static int16_t mob_map_target_y[NUM_MOBS];
static uint8_t mob_flags[NUM_MOBS];
static uint8_t mob_speed_pixels[NUM_MOBS];
static uint8_t mob_speed_frames[NUM_MOBS];
static uint8_t mob_frame_count[NUM_MOBS];
static map_handle_t mob_map[NUM_MOBS];
static struct bb8 mob_bb[NUM_MOBS];
static struct bb16 mob_map_bb[NUM_MOBS];

static void set_map_bb(mob_handle_t h) {
    mob_map_bb[h] =
        bb_add_offset(&mob_bb[h], mob_map_x[h] + mob_sprite_offset_x[h],
                      mob_map_y[h] + mob_sprite_offset_y[h]);
}

void mobs_init(void) {
    for (uint8_t i = 0; i < NUM_MOBS; i++) {
        mob_type[i] = MOB_UNUSED;
        mob_sprite[i] = SPRITE_HANDLE_INV;
    }

    mob_types_init();
}

void mobs_update(map_handle_t map) {
    for (uint8_t h = 0; h < NUM_MOBS; h++) {
        if (mob_type[h] == MOB_UNUSED) {
            continue;
        }
        if (mob_speed_pixels[h]) {
            mob_frame_count[h]++;
            if (mob_frame_count[h] >= mob_speed_frames[h]) {
                mob_frame_count[h] = 0;

                if (mob_map_x[h] < mob_map_target_x[h]) {
                    if (mob_map_target_x[h] - mob_map_x[h] <
                        mob_speed_pixels[h]) {
                        mob_map_x[h] = mob_map_target_x[h];
                    } else {
                        mob_map_x[h] += mob_speed_pixels[h];
                    }
                } else if (mob_map_x[h] > mob_map_target_x[h]) {
                    if (mob_map_x[h] - mob_map_target_x[h] <
                        mob_speed_pixels[h]) {
                        mob_map_x[h] = mob_map_target_x[h];
                    } else {
                        mob_map_x[h] -= mob_speed_pixels[h];
                    }
                }

                if (mob_map_y[h] < mob_map_target_y[h]) {
                    if (mob_map_target_y[h] - mob_map_y[h] <
                        mob_speed_pixels[h]) {
                        mob_map_y[h] = mob_map_target_y[h];
                    } else {
                        mob_map_y[h] += mob_speed_pixels[h];
                    }
                } else if (mob_map_y[h] > mob_map_target_y[h]) {
                    if (mob_map_y[h] - mob_map_target_y[h] <
                        mob_speed_pixels[h]) {
                        mob_map_y[h] = mob_map_target_y[h];
                    } else {
                        mob_map_y[h] -= mob_speed_pixels[h];
                    }
                }
            }
        }

        if (mob_sprite[h] != SPRITE_HANDLE_INV) {
            sprite_set_position(
                mob_sprite[h],
                map_x_to_screen_x(map, mob_map_x[h]) + mob_sprite_offset_x[h],
                map_y_to_screen_y(map, mob_map_y[h]) + mob_sprite_offset_y[h]);
        }

        if (mob_flags[h] & FLAG_HAS_BB) {
            set_map_bb(h);
        }
    }

    // Handlers. Any handler might destroy the mob, so check for existence on each one
    bool do_player_collision = true;
    for (uint8_t h = 0; h < NUM_MOBS; h++) {
        if (mob_type[h] != MOB_UNUSED && mob_has_arrived(h) &&
            (mob_flags[h] & FLAG_TRIGGER_ARRIVED)) {
            mob_flags[h] &= ~FLAG_TRIGGER_ARRIVED;
            mob_on_arrived(mob_type[h], h, map);
        }

        if (do_player_collision && mob_type[h] != MOB_UNUSED &&
            (mob_flags[h] & FLAG_HAS_BB) &&
            bb16_intersect(player_get_map_bb(), &mob_map_bb[h])) {
            mob_on_player_collision(mob_type[h], h);
            do_player_collision = false;
        }

        if (mob_type[h] != MOB_UNUSED && (mob_flags[h] & FLAG_HAS_BB) &&
            player_weapon_collision(&mob_map_bb[h])) {
            mob_on_weapon_collision(mob_type[h], h);
        }
    }

    {
        static uint8_t next_mob = 0;

        mob_on_process(mob_type[next_mob], next_mob, map);

        next_mob++;
        if (next_mob >= NUM_MOBS) {
            next_mob = 0;
        }
    }
}

mob_handle_t mob_create(enum mob_type type, map_handle_t map,
                        struct mob_create_args const* args) {
    for (uint8_t i = 0; i < NUM_MOBS; i++) {
        if (mob_type[i] == MOB_UNUSED) {
            mob_type[i] = type;
            mob_flags[i] = 0;
            mob_map[i] = map;
            mob_sprite_offset_x[i] = 0;
            mob_sprite_offset_y[i] = 0;
            if (!mob_on_create(type, i, map, args)) {
                mob_destroy(i);
                return MOB_HANDLE_INV;
            }
            return i;
        }
    }

    return MOB_HANDLE_INV;
}

void mob_destroy(mob_handle_t h) {
    if (h == MOB_HANDLE_INV) {
        return;
    }
    mob_on_destroy(mob_type[h], h);
    sprite_unref(mob_sprite[h]);
    mob_sprite[h] = SPRITE_HANDLE_INV;
    mob_type[h] = MOB_UNUSED;
    mob_map[h] = MAP_HANDLE_INV;
}

void mob_destroy_by_map(map_handle_t map) {
    for (mob_handle_t h = 0; h < NUM_MOBS; h++) {
        if (mob_type[h] != MOB_UNUSED && mob_map[h] == map) {
            mob_destroy(h);
        }
    }
}

void mob_set_sprite(mob_handle_t h, sprite_handle_t sprite, int8_t offset_x,
                    int8_t offset_y) {
    sprite_ref(sprite);
    sprite_unref(mob_sprite[h]);
    mob_sprite[h] = sprite;
    mob_sprite_offset_x[h] = offset_x;
    mob_sprite_offset_y[h] = offset_y;
}

void mob_set_position(mob_handle_t h, int16_t map_x, int16_t map_y) {
    mob_map_x[h] = map_x;
    mob_map_y[h] = map_y;
}

void mob_set_speed(mob_handle_t h, uint8_t pixels, uint8_t frames) {
    mob_speed_frames[h] = frames;
    mob_speed_pixels[h] = pixels;
}

void mob_set_target(mob_handle_t h, int16_t map_x, int16_t map_y) {
    mob_map_target_x[h] = map_x;
    mob_map_target_y[h] = map_y;
    mob_flags[h] |= FLAG_TRIGGER_ARRIVED;
}

int16_t mob_get_map_x(mob_handle_t h) { return mob_map_x[h]; }

int16_t mob_get_map_y(mob_handle_t h) { return mob_map_y[h]; }

void mob_set_bb(mob_handle_t h, struct bb8 const* bb) {
    mob_bb[h] = *bb;
    mob_flags[h] |= FLAG_HAS_BB;
    set_map_bb(h);
}

void mob_clear_bb(mob_handle_t h) { mob_flags[h] &= ~FLAG_HAS_BB; }

bool mob_has_arrived(mob_handle_t h) {
    return mob_map_y[h] == mob_map_target_y[h] &&
           mob_map_x[h] == mob_map_target_x[h];
}
