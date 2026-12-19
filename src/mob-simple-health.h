/*
 * SPDX-License-Identifier: MIT
 */
#ifndef MOB_SIMPLE_HEALTH_H
#define MOB_SIMPLE_HEALTH_H

#include <stdbool.h>
#include <stdint.h>

typedef int8_t mob_handle_t;

void mob_simple_health_create(mob_handle_t h, uint8_t max_health);
bool mob_simple_health_damage(mob_handle_t h, uint8_t damage);
uint8_t mob_simple_health_get_health(mob_handle_t h);

#endif
