/*
 * SPDX-License-Identifier: MIT
 */
#include "player.h"

#include "gamepad.h"
#include "image-loader.h"
#include "keyboard.h"
#include "map.h"
#include "ria.h"
#include "sprites.h"
#include "trigconst.h"
#include "usb_hid_keys.h"
#include "util.h"

#define PLAYER_SPRITE_PLANE (1)
#define PLAYER_MOVE_ANIMATION_SPEED (15)
#define PLAYER_WEAPON_ANIMATION_SPEED (15)
#define PLAYER_SPRITE_DIM_POW2 POW2_16
#define PLAYER_SPRITE_DIM (1 << PLAYER_SPRITE_DIM_POW2)
#define PLAYER_DAMAGE_COUNTER_INIT (60)
#define PLAYER_DAMAGE_PUSH_SPEED (1)
#define PLAYER_DAMAGE_PUSH_FRAMES (30)

#define FLAG_STOP_ATTACK _BV(0)
#define FLAG_WEAPON_SWITCH _BV(1)

#define FLAIL_MAX_SPEED (3)
#define FLAIL_SPEED_TIMER (FLAIL_360 * 2)

static image_handle_t player_image[DIRECTION_COUNT];
static image_handle_t player_attack_image[DIRECTION_COUNT];
static image_handle_t player_sword_image[DIRECTION_COUNT];
static image_handle_t player_flail_image;
static enum direction player_facing = SOUTH;
static enum weapon player_weapon = WEAPON_SWORD;
static sprite_handle_t player_sprite;
static sprite_handle_t weapon_sprite;
static int16_t player_map_x = 0;
static int16_t player_map_y = 0;
static uint8_t player_tile_x = 0;
static uint8_t player_tile_y = 0;
static uint8_t prev_dir_mask = 0;
static uint8_t prev_facing_dir_mask = 0;
static uint8_t player_speed = 1;
static bool player_attacking = false;
static uint8_t player_flags = 0;
static uint8_t player_health = 3;
static uint8_t player_full_health = 6;
static uint8_t player_heal_remaining = 0;
static struct bb16 player_map_bb;
static struct bb16 weapon_map_bb;
static uint8_t player_damage_counter = 0;
static enum direction player_push_dir;
static uint8_t player_push_counter = 0;
static uint8_t player_flail_angle = 0;
static uint8_t player_flail_dist = 0;
static uint8_t player_flail_speed = 1;
static uint8_t player_flail_timer = 0;

static const int8_t sword_offset_x[DIRECTION_COUNT] = {
    [NORTH] = 0,
    [SOUTH] = 0,
    [EAST] = 7,
    [WEST] = -7,
};

static const int8_t sword_offset_y[DIRECTION_COUNT] = {
    [NORTH] = -9,
    [SOUTH] = 8,
    [EAST] = -6,
    [WEST] = 6,
};

static const struct bb8 sword_bb[DIRECTION_COUNT] = {
    [NORTH] =
        {
            .north = 0,
            .south = 9,
            .east = 15,
            .west = 12,
        },
    [SOUTH] =
        {
            .north = 6,
            .south = 15,
            .east = 3,
            .west = 0,
        },
    [EAST] =
        {
            .north = 12,
            .south = 15,
            .east = 15,
            .west = 6,
        },
    [WEST] =
        {
            .north = 0,
            .south = 3,
            .east = 9,
            .west = 0,
        },
};

static const struct bb8 flail_bb = {
    .north = 5,
    .west = 4,
    .south = 11,
    .east = 10,
};

static const int8_t inspect_offset_x[DIRECTION_COUNT] = {
    [NORTH] = PLAYER_SPRITE_DIM / 2,
    [SOUTH] = PLAYER_SPRITE_DIM / 2,
    [EAST] = PLAYER_SPRITE_DIM + 4,
    [WEST] = -4,
};

static const int8_t inspect_offset_y[DIRECTION_COUNT] = {
    [NORTH] = 0,
    [SOUTH] = PLAYER_SPRITE_DIM + 4,
    [EAST] = PLAYER_SPRITE_DIM / 2,
    [WEST] = PLAYER_SPRITE_DIM / 2,
};

static const struct bb8 player_move_bb = {
    .north = PLAYER_SPRITE_DIM - 7,  // 6 pixels from bottom of sprite
    .south = PLAYER_SPRITE_DIM - 1,  // bottom of sprite
    .west = 3,                       // 3 pixels from the left of sprite
    .east = PLAYER_SPRITE_DIM - 4,   // 3 pixels from the right of sprite
};

static const struct bb8 player_collision_bb = {
    .north = 3,                      // 3 pixels from top of sprite
    .south = PLAYER_SPRITE_DIM - 1,  // bottom of sprite
    .west = 3,                       // 3 pixels from the left of sprite
    .east = PLAYER_SPRITE_DIM - 4,   // 3 pixels from the right of sprite
};

#define FLAIL_R (35)

// A half sine wave describing the position of the flail relative to the
// player. The other half is derived by wrapping and subtracting values, and
// the cosine is derived by adding an offset of half the length
static const int8_t flail_table[] = {
    SIN_0 * FLAIL_R,   SIN_5 * FLAIL_R,   SIN_10 * FLAIL_R,  SIN_15 * FLAIL_R,
    SIN_20 * FLAIL_R,  SIN_25 * FLAIL_R,  SIN_30 * FLAIL_R,  SIN_35 * FLAIL_R,
    SIN_40 * FLAIL_R,  SIN_45 * FLAIL_R,  SIN_50 * FLAIL_R,  SIN_55 * FLAIL_R,
    SIN_60 * FLAIL_R,  SIN_65 * FLAIL_R,  SIN_70 * FLAIL_R,  SIN_75 * FLAIL_R,
    SIN_80 * FLAIL_R,  SIN_85 * FLAIL_R,  SIN_90 * FLAIL_R,  SIN_95 * FLAIL_R,
    SIN_100 * FLAIL_R, SIN_105 * FLAIL_R, SIN_110 * FLAIL_R, SIN_115 * FLAIL_R,
    SIN_120 * FLAIL_R, SIN_125 * FLAIL_R, SIN_130 * FLAIL_R, SIN_135 * FLAIL_R,
    SIN_140 * FLAIL_R, SIN_145 * FLAIL_R, SIN_150 * FLAIL_R, SIN_155 * FLAIL_R,
    SIN_160 * FLAIL_R, SIN_165 * FLAIL_R, SIN_170 * FLAIL_R, SIN_175 * FLAIL_R,
};

#define FLAIL_0 (0)
#define FLAIL_90 (ARRAY_SIZE(flail_table) / 2)
#define FLAIL_180 ARRAY_SIZE(flail_table)
#define FLAIL_270 ((ARRAY_SIZE(flail_table) * 3) / 2)
#define FLAIL_360 (ARRAY_SIZE(flail_table) * 2)

static int8_t flail_sin(uint8_t angle) {
    if (angle < FLAIL_180) {
        return -flail_table[angle];
    }

    return flail_table[angle - FLAIL_180];
}

static int8_t flail_cos(uint8_t angle) {
    if (angle < FLAIL_90) {
        return -flail_table[angle + FLAIL_90];
    }

    if (angle < FLAIL_270) {
        return flail_table[angle - FLAIL_90];
    }

    return -flail_table[angle - FLAIL_270];
}

#define load_player_images(var, name)                                     \
    do {                                                                  \
        var[NORTH] = image_load("ROM:" name ":North", IMAGE_MODE_SPRITE); \
        var[SOUTH] = image_load("ROM:" name ":South", IMAGE_MODE_SPRITE); \
        var[EAST] = image_load("ROM:" name ":East", IMAGE_MODE_SPRITE);   \
        var[WEST] = image_load("ROM:" name ":West", IMAGE_MODE_SPRITE);   \
    } while (0);

void player_init(void) {
    load_player_images(player_image, "player");
    load_player_images(player_attack_image, "player_attack");
    load_player_images(player_sword_image, "sword");
    player_flail_image = image_load("ROM:flail", IMAGE_MODE_SPRITE);

    player_sprite = sprite_create(PLAYER_SPRITE_PLANE);
    sprite_set_image(player_sprite, player_image[player_facing], true);
    sprite_set_animation_direction(player_sprite, 0x66);

    weapon_sprite = sprite_create(PLAYER_SPRITE_PLANE);
    sprite_set_image(weapon_sprite, player_sword_image[player_facing], true);
    sprite_set_animation_speed(weapon_sprite, PLAYER_WEAPON_ANIMATION_SPEED);
}

void player_update(map_handle_t map) {
    enum direction new_facing = player_facing;

    uint8_t dir_mask = 0;
    uint8_t btn_input = gamepad_get_btn0(0);
    if (key_is_pressed(HID_KEY_SPACEBAR)) {
        btn_input |= RIA_GAMEPAD_BTN0_A;
    }

    if (key_is_pressed(HID_KEY_J)) {
        btn_input |= RIA_GAMEPAD_BTN0_B;
    }

    // Conveniently, the left stick and dpad have the same bit mapping so
    // they can be or'd together
    uint8_t gamepad_dir_input = gamepad_get_dpad(0) | gamepad_get_stick(0);

    if (key_is_pressed(HID_KEY_W) ||
        (gamepad_dir_input & RIA_GAMEPAD_DPAD_UP)) {
        dir_mask |= _BV(NORTH);
    }
    if (key_is_pressed(HID_KEY_A) ||
        (gamepad_dir_input & RIA_GAMEPAD_DPAD_LEFT)) {
        dir_mask |= _BV(WEST);
    }
    if (key_is_pressed(HID_KEY_S) ||
        (gamepad_dir_input & RIA_GAMEPAD_DPAD_DOWN)) {
        dir_mask |= _BV(SOUTH);
    }
    if (key_is_pressed(HID_KEY_D) ||
        (gamepad_dir_input & RIA_GAMEPAD_DPAD_RIGHT)) {
        dir_mask |= _BV(EAST);
    }
    if (player_heal_remaining) {
        player_health++;
        player_health = min(player_health, player_full_health);
        player_heal_remaining--;
    }

    if (btn_input & RIA_GAMEPAD_BTN0_B) {
        if ((player_flags & FLAG_WEAPON_SWITCH) == 0) {
            player_flags |= FLAG_WEAPON_SWITCH | FLAG_STOP_ATTACK;

            switch (player_weapon) {
                case WEAPON_SWORD:
                    player_weapon = WEAPON_FLAIL;
                    break;
                case WEAPON_FLAIL:
                    player_weapon = WEAPON_SWORD;
                    break;
            }
        }
    } else {
        player_flags &= ~FLAG_WEAPON_SWITCH;
    }

    bool attacking = false;
    if (btn_input & RIA_GAMEPAD_BTN0_A) {
        if (!(player_flags & FLAG_STOP_ATTACK)) {
            attacking = true;
        }
    } else {
        player_flags &= ~FLAG_STOP_ATTACK;
    }

    int16_t new_x = player_map_x;
    int16_t new_y = player_map_y;

    // If there is any overlap between the previous facing direction and the
    // new direction input, only use the overlap for determining the new facing
    // direction. This locks the player into looking the same direction as long
    // as that direction is held, allowing the player to slide left and right
    // while moving that direction. Once that direction is released, a new
    // facing direction will be chosen.
    uint8_t facing_dir_mask = dir_mask & prev_facing_dir_mask;
    if (!facing_dir_mask) {
        facing_dir_mask = dir_mask;
    }

    if (dir_mask) {
        if (!attacking) {
            foreach_direction(d) {
                if (facing_dir_mask & _BV(d)) {
                    new_facing = d;
                    break;
                }
            }
        }
        // Keep facing the same direction and slide around
        if (dir_mask & _BV(NORTH)) {
            new_y -= player_speed;
        }

        if (dir_mask & _BV(SOUTH)) {
            new_y += player_speed;
        }

        if (dir_mask & _BV(EAST)) {
            new_x += player_speed;
        }

        if (dir_mask & _BV(WEST)) {
            new_x -= player_speed;
        }
    }

    if (player_push_counter) {
        switch (player_push_dir) {
            case NORTH:
                new_y -= PLAYER_DAMAGE_PUSH_SPEED;
                break;

            case SOUTH:
                new_y += PLAYER_DAMAGE_PUSH_SPEED;
                break;

            case EAST:
                new_x += PLAYER_DAMAGE_PUSH_SPEED;
                break;

            case WEST:
                new_x -= PLAYER_DAMAGE_PUSH_SPEED;
                break;
        }
        player_push_counter--;
    }

    struct bb16 old_bb =
        bb_add_offset(&player_move_bb, player_map_x, player_map_y);
    struct bb16 new_bb = bb_add_offset(&player_move_bb, new_x, new_y);

    bool n_passable = new_bb.north >= 0 &&
                      map_is_passable(map, map_x_to_tile_x(map, old_bb.east),
                                      map_y_to_tile_y(map, new_bb.north)) &&
                      map_is_passable(map, map_y_to_tile_y(map, old_bb.west),
                                      map_y_to_tile_y(map, new_bb.north));

    bool s_passable = new_bb.south < map_get_height_px(map) &&
                      map_is_passable(map, map_x_to_tile_x(map, old_bb.east),
                                      map_y_to_tile_y(map, new_bb.south)) &&
                      map_is_passable(map, map_y_to_tile_y(map, old_bb.west),
                                      map_y_to_tile_y(map, new_bb.south));

    bool e_passable = new_bb.east < map_get_width_px(map) &&
                      map_is_passable(map, map_x_to_tile_x(map, new_bb.east),
                                      map_y_to_tile_y(map, old_bb.north)) &&
                      map_is_passable(map, map_x_to_tile_x(map, new_bb.east),
                                      map_y_to_tile_y(map, old_bb.south));
    bool w_passable = new_bb.west >= 0 &&
                      map_is_passable(map, map_x_to_tile_x(map, new_bb.west),
                                      map_y_to_tile_y(map, old_bb.north)) &&
                      map_is_passable(map, map_x_to_tile_x(map, new_bb.west),
                                      map_y_to_tile_y(map, old_bb.south));

    if (new_x > player_map_x) {
        // East
        if (e_passable) {
            player_map_x = new_x;
        }
    } else if (new_x < player_map_x) {
        // West
        if (w_passable) {
            player_map_x = new_x;
        }
    }

    if (new_y > player_map_y) {
        // South
        if (s_passable) {
            player_map_y = new_y;
        }
    } else if (new_y < player_map_y) {
        // North
        if (n_passable) {
            player_map_y = new_y;
        }
    }

    // Animation
    if (dir_mask && !prev_dir_mask) {
        // Started moving
        sprite_set_animation_speed(player_sprite, PLAYER_MOVE_ANIMATION_SPEED);
    } else if (!dir_mask && prev_dir_mask) {
        // Stopped moving
        sprite_set_animation_speed(player_sprite, 0);
        sprite_set_frame(player_sprite, 0);
        sprite_set_animation_direction(player_sprite, 0x66);
    }
    prev_dir_mask = dir_mask;
    prev_facing_dir_mask = facing_dir_mask;

    if (new_facing != player_facing || attacking != player_attacking) {
        player_facing = new_facing;
        player_attacking = attacking;
        if (attacking) {
            sprite_set_image(player_sprite, player_attack_image[player_facing],
                             false);
        } else {
            sprite_set_image(player_sprite, player_image[player_facing], false);
        }

        switch (player_weapon) {
            case WEAPON_SWORD:
                sprite_set_image(weapon_sprite,
                                 player_sword_image[player_facing], true);
                break;

            case WEAPON_FLAIL:
                sprite_set_image(weapon_sprite, player_flail_image, true);
                break;
        }
    }

    bool const hide_sprites = (player_damage_counter & 3) == 1;

    if (hide_sprites) {
        sprite_hide(player_sprite);
    } else {
        sprite_set_position(player_sprite, map_x_to_screen_x(map, player_map_x),
                            map_y_to_screen_y(map, player_map_y));
    }

    if (player_damage_counter) {
        player_damage_counter--;
    }

    player_tile_x = map_x_to_tile_x(map, player_get_center_map_x());
    player_tile_y = map_y_to_tile_y(map, player_get_center_map_y());

    player_map_bb =
        bb_add_offset(&player_collision_bb, player_map_x, player_map_y);

    if (attacking) {
        int16_t weapon_map_x;
        int16_t weapon_map_y;

        switch (player_weapon) {
            case WEAPON_SWORD:
                weapon_map_x = player_map_x + sword_offset_x[player_facing];
                weapon_map_y = player_map_y + sword_offset_y[player_facing];
                weapon_map_bb = bb_add_offset(&sword_bb[player_facing],
                                              weapon_map_x, weapon_map_y);
                break;
            case WEAPON_FLAIL:
                if (player_flail_dist < FLAIL_R) {
                    switch (player_facing) {
                        case NORTH:
                            weapon_map_x = player_map_x;
                            weapon_map_y = player_map_y - player_flail_dist;
                            player_flail_angle = FLAIL_0;
                            break;

                        case SOUTH:
                            weapon_map_x = player_map_x;
                            weapon_map_y = player_map_y + player_flail_dist;
                            player_flail_angle = FLAIL_180;
                            break;

                        case EAST:
                            weapon_map_x = player_map_x + player_flail_dist;
                            weapon_map_y = player_map_y;
                            player_flail_angle = FLAIL_270;
                            break;

                        case WEST:
                            weapon_map_x = player_map_x - player_flail_dist;
                            weapon_map_y = player_map_y;
                            player_flail_angle = FLAIL_90;
                            break;
                    }

                    player_flail_dist += 2;
                    player_flail_speed = 1;
                    player_flail_timer = FLAIL_SPEED_TIMER;
                } else {
                    if (player_flail_speed < FLAIL_MAX_SPEED) {
                        player_flail_timer--;
                        if (player_flail_timer == 0) {
                            player_flail_timer = FLAIL_SPEED_TIMER;
                            player_flail_speed++;
                        }
                    }

                    player_flail_angle += player_flail_speed;
                    if (player_flail_angle >= FLAIL_360) {
                        player_flail_angle -= FLAIL_360;
                    }
                    weapon_map_x = player_map_x + flail_sin(player_flail_angle);
                    weapon_map_y = player_map_y + flail_cos(player_flail_angle);
                }

                weapon_map_bb =
                    bb_add_offset(&flail_bb, weapon_map_x, weapon_map_y);

                break;
        }

        if (hide_sprites) {
            sprite_hide(weapon_sprite);
        } else {
            sprite_set_position(weapon_sprite,
                                map_x_to_screen_x(map, weapon_map_x),
                                map_y_to_screen_y(map, weapon_map_y));
        }
    } else {
        player_flail_dist = 0;
        sprite_hide(weapon_sprite);
    }

    map_center(map, player_map_x + PLAYER_SPRITE_DIM / 2,
               player_map_y + PLAYER_SPRITE_DIM / 2);
}

void player_set_pos(int16_t map_x, int16_t map_y) {
    player_map_x = map_x;
    player_map_y = map_y;
}

uint8_t player_get_health(void) { return player_health; }

uint8_t player_get_full_health(void) { return player_full_health; }

bool player_damage(uint8_t damage) {
    if (player_damage_counter == 0) {
        if (damage > player_health) {
            player_health = 0;
        } else {
            player_health -= damage;
        }
        player_damage_counter = PLAYER_DAMAGE_COUNTER_INIT;
        player_stop_attack();
        return true;
    }
    return false;
}

void player_push(enum direction direction, uint8_t frames) {
    player_push_dir = direction;
    player_push_counter = frames;
}

void player_damage_from(uint8_t damage, uint16_t map_x, uint16_t map_y) {
    if (player_damage(damage)) {
        player_push(dir_from(map_x, map_y, player_get_center_map_x(),
                             player_get_center_map_y()),
                    PLAYER_DAMAGE_PUSH_FRAMES);
    }
}

void player_heal(uint8_t heal) { player_heal_remaining += heal; }

void player_get_inspect(int16_t* map_x, int16_t* map_y) {
    *map_x = player_map_x + inspect_offset_x[player_facing];
    *map_y = player_map_y + inspect_offset_y[player_facing];
}

int16_t player_get_map_x(void) { return player_map_x; }

int16_t player_get_center_map_x(void) {
    return player_get_map_x() + PLAYER_SPRITE_DIM / 2;
}

int16_t player_get_map_y(void) { return player_map_y; }
int16_t player_get_center_map_y(void) {
    return player_get_map_y() + PLAYER_SPRITE_DIM / 2;
}

uint8_t player_get_tile_x(void) { return player_tile_x; }

uint8_t player_get_tile_y(void) { return player_tile_y; }

struct bb16 const* player_get_map_bb(void) { return &player_map_bb; }

bool player_weapon_collision(struct bb16 const* map_bb) {
    return player_attacking && bb16_intersect(map_bb, &weapon_map_bb);
}

void player_stop_attack(void) { player_flags |= FLAG_STOP_ATTACK; }

enum direction player_get_facing(void) { return player_facing; }

uint8_t player_get_weapon_damage(void) {
    switch (player_weapon) {
        case WEAPON_SWORD:
            return 1;

        case WEAPON_FLAIL:
            return player_flail_speed;
    }
}

enum direction player_weapon_push_direction(int16_t map_x, int16_t map_y) {
    switch (player_weapon) {
        case WEAPON_SWORD:
            return player_facing;

        case WEAPON_FLAIL:
            return dir_from(player_map_x, player_map_y, map_x, map_y);
    }
}

