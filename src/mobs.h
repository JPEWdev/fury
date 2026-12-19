/*
 * SPDX-License-Identifier: MIT
 */
#ifndef _MOB_H
#define _MOB_H

#include <inttypes.h>
#include <stdbool.h>

#include "mob-types.h"
#include "util.h"

typedef int8_t mob_handle_t;
typedef int8_t sprite_handle_t;
typedef uint8_t map_handle_t;

struct mob_create_args {
    uint8_t tile_x;
    uint8_t tile_y;
};

#define MOB_HANDLE_INV (-1)

#define NUM_MOBS (16)

void mobs_init(void);
void mobs_update(map_handle_t map);

mob_handle_t mob_create(enum mob_type type, map_handle_t map,
                        struct mob_create_args const* args);
void mob_destroy(mob_handle_t h);
void mob_destroy_by_map(map_handle_t map);
void mob_set_sprite(mob_handle_t h, sprite_handle_t sprite, int8_t offset_x,
                    int8_t offset_y);
void mob_set_position(mob_handle_t h, int16_t map_x, int16_t map_y);
void mob_set_speed(mob_handle_t h, uint8_t pixels, uint8_t frames);
void mob_set_target(mob_handle_t h, int16_t map_x, int16_t map_y);
map_handle_t mob_get_map_handle(mob_handle_t h);
int16_t mob_get_map_x(mob_handle_t h);
int16_t mob_get_map_y(mob_handle_t h);
uint8_t mob_get_map_tile_x(mob_handle_t h);
uint8_t mob_get_map_tile_y(mob_handle_t h);
void mob_set_bb(mob_handle_t h, struct bb8 const* bb);
void mob_clear_bb(mob_handle_t h);
bool mob_has_arrived(mob_handle_t h);

// Handlers. Do not call directly
void mob_types_init(void);
void mob_on_arrived(enum mob_type type, mob_handle_t h, map_handle_t map);
bool mob_on_create(enum mob_type type, mob_handle_t h, map_handle_t map,
                   struct mob_create_args const* args);
void mob_on_destroy(enum mob_type type, mob_handle_t h);
void mob_on_process(enum mob_type type, mob_handle_t h, map_handle_t map);
void mob_on_player_collision(enum mob_type type, mob_handle_t h);
void mob_on_weapon_collision(enum mob_type type, mob_handle_t h);
void mob_flash(mob_handle_t h, uint8_t frames);
void mob_push(mob_handle_t h, enum direction direction, uint8_t distance,
              uint8_t speed);

#endif

