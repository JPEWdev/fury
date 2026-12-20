/*
 * SPDX-License-Identifier: MIT
 */
#ifndef _PLAYER_H
#define _PLAYER_H

#include <stdint.h>

#include "util.h"

#define PLAYER_MAX_HEALTH (20)

typedef uint8_t map_handle_t;

enum weapon : uint8_t {
    WEAPON_SWORD,
    WEAPON_FLAIL,
};

void player_init(void);
void player_update(map_handle_t map);
void player_set_pos(int16_t map_x, int16_t map_y);
uint8_t player_get_health(void);
uint8_t player_get_full_health(void);
bool player_damage(uint8_t damage);
void player_push(enum direction direction, uint8_t frames);
void player_damage_from(uint8_t damage, uint16_t map_x, uint16_t map_y);
void player_heal(uint8_t heal);
void player_get_inspect(int16_t* map_x, int16_t* map_y);
int16_t player_get_map_x(void);
int16_t player_get_center_map_x(void);
int16_t player_get_map_y(void);
int16_t player_get_center_map_y(void);
uint8_t player_get_tile_x(void);
uint8_t player_get_tile_y(void);
struct bb16 const* player_get_map_bb(void);
bool player_weapon_collision(struct bb16 const* map_bb);
void player_stop_attack(void);
enum direction player_get_facing(void);
uint8_t player_get_weapon_damage(void);
enum direction player_weapon_push_direction(int16_t map_x, int16_t map_y);

#endif
