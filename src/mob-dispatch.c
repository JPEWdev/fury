/*
 * SPDX-License-Identifier: MIT
 */
#include "mobs.h"
#include "skeleton.h"

#define DISPATCH(type, func, ...)      \
    case MOB_##type:                   \
        type##_on_##func(__VA_ARGS__); \
        break

#define DISPATCH_NULL(type) \
    case MOB_##type:        \
        break

void mob_on_arrived(enum mob_type type, mob_handle_t h, map_handle_t map) {
    switch (type) {
        DISPATCH_NULL(UNUSED);
        DISPATCH(SKELETON, arrived, h, map);
    }
}

#define CREATE(type) \
    case MOB_##type: \
        return type##_create(map, tile_x, tile_y)

mob_handle_t mob_type_create(enum mob_type type, map_handle_t map,
                             uint8_t tile_x, uint8_t tile_y) {
    switch (type) {
        CREATE(SKELETON);
        case MOB_UNUSED:
            return MOB_HANDLE_INV;
    }
}

void mob_on_destroy(enum mob_type type, mob_handle_t h) {
    switch (type) {
        DISPATCH_NULL(UNUSED);
        DISPATCH(SKELETON, destroy, h);
    }
}
