/*
 * SPDX-License-Identifier: MIT
 */
#ifndef _SPRITES_H
#define _SPRITES_H

#include <stdbool.h>
#include <stdint.h>

typedef int8_t sprite_handle_t;
typedef int8_t image_handle_t;

#define SPRITE_HANDLE_INV (-1)

#define SPRITE_ANIMATION_FRAMES_MAX (4)
#define SPRITE_ANIMATION_FRAME_REPEAT (0xFF)

void init_sprite_plane(uint8_t plane, uint8_t bpp_pow2, uint8_t size_pow2,
                       uint16_t first_scanline, uint16_t last_scanline);
void update_sprites(void);

sprite_handle_t sprite_create(uint8_t plane);
void sprite_set_image(sprite_handle_t h, image_handle_t image,
                      bool reset_animation);
void sprite_ref(sprite_handle_t h);
void sprite_unref(sprite_handle_t h);
void sprite_set_position(sprite_handle_t h, int16_t x, int16_t y);
void sprite_set_animation_speed(sprite_handle_t h, uint16_t frames);
void sprite_set_animation_direction(sprite_handle_t h, uint8_t dir_mask);
void sprite_next_frame(sprite_handle_t h);
uint8_t sprite_get_frame(sprite_handle_t h);
void sprite_set_frame(sprite_handle_t h, uint8_t frame);
uint8_t sprite_get_num_frames(sprite_handle_t h);
void sprite_hide(sprite_handle_t h);

#endif
