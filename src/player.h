/*
 * SPDX-License-Identifier: MIT
 */
#ifndef _PLAYER_H
#define _PLAYER_H

#include <stdint.h>

#define PLAYER_MAX_HEALTH (20)

typedef uint8_t map_handle_t;

void player_init(void);
void player_update(map_handle_t map);
void player_set_pos(int16_t map_x, int16_t map_y);
uint8_t player_get_health(void);
uint8_t player_get_full_health(void);
void player_damage(uint8_t damage);
void player_heal(uint8_t heal);
void player_get_inspect(int16_t* map_x, int16_t* map_y);
int16_t player_get_map_x(void);
int16_t player_get_center_map_x(void);
int16_t player_get_map_y(void);
int16_t player_get_center_map_y(void);
uint8_t player_get_tile_x(void);
uint8_t player_get_tile_y(void);

#endif
