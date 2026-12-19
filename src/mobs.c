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
#define FLAG_PUSH _BV(2)

static uint8_t mob_type[NUM_MOBS];
static sprite_handle_t mob_sprite[NUM_MOBS];
static int8_t mob_sprite_offset_x[NUM_MOBS];
static int8_t mob_sprite_offset_y[NUM_MOBS];
static int16_t mob_map_x[NUM_MOBS];
static int16_t mob_map_y[NUM_MOBS];
static int16_t mob_map_target_x[NUM_MOBS];
static int16_t mob_map_target_y[NUM_MOBS];
static uint8_t mob_map_tile_x[NUM_MOBS];
static uint8_t mob_map_tile_y[NUM_MOBS];
static uint8_t mob_flags[NUM_MOBS];
static uint8_t mob_speed_pixels[NUM_MOBS];
static uint8_t mob_speed_frames[NUM_MOBS];
static uint8_t mob_frame_count[NUM_MOBS];
static map_handle_t mob_map[NUM_MOBS];
static struct bb8 mob_bb[NUM_MOBS];
static struct bb16 mob_map_bb[NUM_MOBS];
static uint8_t mob_flash_timer[NUM_MOBS];
static uint8_t mob_push_speed[NUM_MOBS];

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

void mobs_update(void) {
    for (uint8_t h = 0; h < NUM_MOBS; h++) {
        map_handle_t const map = mob_get_map_handle(h);
        if (mob_type[h] == MOB_UNUSED) {
            continue;
        }
        uint8_t speed_pixels;
        uint8_t speed_frames;
        if (mob_flags[h] & FLAG_PUSH) {
            speed_pixels = mob_push_speed[h];
            speed_frames = 0;
        } else {
            speed_pixels = mob_speed_pixels[h];
            speed_frames = mob_speed_frames[h];
        }

        int16_t new_map_x = mob_map_x[h];
        int16_t new_map_y = mob_map_y[h];

        if (speed_pixels) {
            mob_frame_count[h]++;
            if (mob_frame_count[h] >= speed_frames) {
                mob_frame_count[h] = 0;

                if (new_map_x < mob_map_target_x[h]) {
                    if (mob_map_target_x[h] - new_map_x < speed_pixels) {
                        new_map_x = mob_map_target_x[h];
                    } else {
                        new_map_x += speed_pixels;
                    }
                } else if (new_map_x > mob_map_target_x[h]) {
                    if (new_map_x - mob_map_target_x[h] < speed_pixels) {
                        new_map_x = mob_map_target_x[h];
                    } else {
                        new_map_x -= speed_pixels;
                    }
                }

                if (new_map_y < mob_map_target_y[h]) {
                    if (mob_map_target_y[h] - new_map_y < speed_pixels) {
                        new_map_y = mob_map_target_y[h];
                    } else {
                        new_map_y += speed_pixels;
                    }
                } else if (new_map_y > mob_map_target_y[h]) {
                    if (new_map_y - mob_map_target_y[h] < speed_pixels) {
                        new_map_y = mob_map_target_y[h];
                    } else {
                        new_map_y -= speed_pixels;
                    }
                }
            }
        }

        if (new_map_x != mob_map_x[h] || new_map_y != mob_map_y[h]) {
            if (mob_flags[h] & FLAG_PUSH) {
                uint8_t const new_tile_x = map_x_to_tile_x(map, new_map_x);
                uint8_t const new_tile_y = map_y_to_tile_y(map, new_map_y);
                if (!map_is_passable(map, new_tile_x, new_tile_y)) {
                    mob_map_target_x[h] = mob_map_x[h];
                    mob_map_target_y[h] = mob_map_y[h];
                } else {
                    mob_map_x[h] = new_map_x;
                    mob_map_y[h] = new_map_y;
                }
            } else {
                mob_map_x[h] = new_map_x;
                mob_map_y[h] = new_map_y;
            }
            mob_map_tile_x[h] = map_x_to_tile_x(map, mob_map_x[h]);
            mob_map_tile_y[h] = map_y_to_tile_y(map, mob_map_y[h]);
        }

        if (mob_has_arrived(h)) {
            mob_flags[h] &= ~FLAG_PUSH;
        }

        if (mob_sprite[h] != SPRITE_HANDLE_INV) {
            if ((mob_flash_timer[h] & 3) == 1) {
                sprite_hide(mob_sprite[h]);
            } else {
                sprite_set_position(mob_sprite[h],
                                    map_x_to_screen_x(map, mob_map_x[h]) +
                                        mob_sprite_offset_x[h],
                                    map_y_to_screen_y(map, mob_map_y[h]) +
                                        mob_sprite_offset_y[h]);
            }
        }

        if (mob_flash_timer[h]) {
            mob_flash_timer[h]--;
        }

        if (mob_flags[h] & FLAG_HAS_BB) {
            set_map_bb(h);
        }
    }

    // Handlers. Any handler might destroy the mob, so check for existence on
    // each one
    bool do_player_collision = true;
    for (uint8_t h = 0; h < NUM_MOBS; h++) {
        if (mob_type[h] != MOB_UNUSED && mob_has_arrived(h) &&
            (mob_flags[h] & FLAG_TRIGGER_ARRIVED)) {
            mob_flags[h] &= ~FLAG_TRIGGER_ARRIVED;
            mob_on_arrived(mob_type[h], h);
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

        mob_on_process(mob_type[next_mob], next_mob);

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
            mob_flash_timer[i] = 0;
            mob_map_x[i] = map_tile_x_center(map, args->tile_x);
            mob_map_y[i] = map_tile_y_center(map, args->tile_y);
            mob_map_tile_x[i] = args->tile_x;
            mob_map_tile_y[i] = args->tile_y;
            mob_map_target_x[i] = mob_map_x[i];
            mob_map_target_y[i] = mob_map_y[i];
            if (!mob_on_create(type, i, args)) {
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
    mob_map_tile_x[h] = map_x_to_tile_x(mob_get_map_handle(h), map_x);
    mob_map_tile_y[h] = map_y_to_tile_y(mob_get_map_handle(h), map_y);
}

void mob_set_speed(mob_handle_t h, uint8_t pixels, uint8_t frames) {
    mob_speed_frames[h] = frames;
    mob_speed_pixels[h] = pixels;
}

void mob_set_target(mob_handle_t h, int16_t map_x, int16_t map_y) {
    if (mob_flags[h] & FLAG_PUSH) {
        // MOB is being pushed
        return;
    }
    mob_map_target_x[h] = map_x;
    mob_map_target_y[h] = map_y;
    mob_flags[h] |= FLAG_TRIGGER_ARRIVED;
}

map_handle_t mob_get_map_handle(mob_handle_t h) { return mob_map[h]; }

int16_t mob_get_map_x(mob_handle_t h) { return mob_map_x[h]; }

int16_t mob_get_map_y(mob_handle_t h) { return mob_map_y[h]; }

uint8_t mob_get_map_tile_x(mob_handle_t h) { return mob_map_tile_x[h]; }

uint8_t mob_get_map_tile_y(mob_handle_t h) { return mob_map_tile_y[h]; }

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

void mob_flash(mob_handle_t h, uint8_t frames) { mob_flash_timer[h] = frames; }

void mob_push(mob_handle_t h, enum direction direction, uint8_t distance,
              uint8_t speed) {
    map_handle_t const map = mob_map[h];

    int16_t target_map_x = mob_map_x[h];
    int16_t target_map_y = mob_map_y[h];

    switch (direction) {
        case NORTH: {
            target_map_y -= distance;
            if (target_map_y < 0) {
                target_map_y = 0;
            }
            break;
        }

        case SOUTH:
            target_map_y += distance;
            if (target_map_y >= map_get_height_px(map)) {
                target_map_y = map_get_height_px(map) - 1;
            }
            break;

        case EAST:
            target_map_x += distance;
            if (target_map_x >= map_get_width_px(map)) {
                target_map_x = map_get_width_px(map) - 1;
            }
            break;

        case WEST:
            target_map_x -= distance;
            if (target_map_x < 0) {
                target_map_x = 0;
            }
            break;
    }

    mob_set_target(h, target_map_x, target_map_y);
    mob_flags[h] |= FLAG_PUSH;
    mob_push_speed[h] = speed;
}
