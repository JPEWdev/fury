/*
 * SPDX-License-Identifier: MIT
 */
#include "mob-simple-health.h"

#include "mobs.h"

static uint8_t mob_health[NUM_MOBS];

void mob_simple_health_create(mob_handle_t h, uint8_t max_health) {
    mob_health[h] = max_health;
}

bool mob_simple_health_damage(mob_handle_t h, uint8_t damage) {
    mob_flash(h, 30);
    if (damage >= mob_health[h]) {
        mob_health[h] = 0;
        return true;
    }
    mob_health[h] -= damage;
    return false;
}

uint8_t mob_simple_health_get_health(mob_handle_t h) { return mob_health[h]; }

