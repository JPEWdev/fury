/*
 * SPDX-License-Identifier: MIT
 */

#include "sprites.h"

#include "debug.h"
#include "image-loader.h"
#include "util.h"
#include "xram.h"

#define HIDE_X (1000)
#define HIDE_Y (1000)

#define FLAG_IN_USE _BV(0)

#define NUM_SPRITES ARRAY_SIZE(XRAM.sprites)

static uint8_t sprite_ref_count[NUM_SPRITES];
static image_handle_t sprite_image[NUM_SPRITES];
static int16_t sprite_x[NUM_SPRITES];
static int16_t sprite_y[NUM_SPRITES];
static uint8_t sprite_frame[NUM_SPRITES];
static uint16_t sprite_animation_timer_target[NUM_SPRITES];
static uint16_t sprite_animation_timer[NUM_SPRITES];
static uint8_t sprite_animation_dir[NUM_SPRITES];
static uint8_t plane_bpp_pow2[VGA_NUM_PLANES];
static uint8_t plane_size_pow2[VGA_NUM_PLANES];

static void rotate_animation(sprite_handle_t h) {
    sprite_animation_dir[h] =
        (sprite_animation_dir[h] << 7) | (sprite_animation_dir[h] >> 1);
}

static void next_frame(sprite_handle_t h) {
    if (sprite_animation_dir[h] & 0x1) {
        // Backwards
        if (sprite_frame[h] == 0) {
            sprite_frame[h] = image_get_num_frames(sprite_image[h]);
        }
        sprite_frame[h]--;
    } else {
        // Forwards
        sprite_frame[h]++;
        if (sprite_frame[h] >= image_get_num_frames(sprite_image[h])) {
            sprite_frame[h] = 0;
        }
    }
    rotate_animation(h);
}

void init_sprites(void) {}

void init_sprite_plane(uint8_t plane, uint8_t bpp_pow2, uint8_t size_pow2,
                       uint16_t first_scanline, uint16_t last_scanline) {
    int ret =
        xreg_vga_mode(VGA_MODE_SPRITE, bpp_pow2 | (size_pow2 - 3) << 3,
                      XRAM_ADDR(sprites[plane * SPRITES_PER_PLANE]),
                      SPRITES_PER_PLANE, plane, first_scanline, last_scanline);
    if (ret != 0) {
        FATAL("Sprite init faile %d", ret);
        return;
    }
    plane_bpp_pow2[plane] = bpp_pow2;
    plane_size_pow2[plane] = size_pow2;

    for (uint8_t i = 0; i < NUM_SPRITES; i++) {
        sprite_x[i] = HIDE_X;
        sprite_y[i] = HIDE_Y;
    }

    RIA.addr0 = XRAM_ADDR(sprites[0].palette_ptr);
    RIA.step0 = sizeof(XRAM.sprites[0]);
    for (uint8_t i = 0; i < NUM_SPRITES; i++) {
        RIA.rw0 = 0xFF;
    }
    RIA.addr0 = XRAM_ADDR(sprites[0].palette_ptr) + 1;
    for (uint8_t i = 0; i < NUM_SPRITES; i++) {
        RIA.rw0 = 0xFF;
    }
}

void update_sprites(void) {
    // Frame critical; should happen during vblank
    RIA.addr0 = XRAM_ADDR(sprites[0].x_pos_px);
    RIA.step0 = sizeof(XRAM.sprites[0]);
    for (uint8_t i = 0; i < NUM_SPRITES; i++) {
        RIA.rw0 = sprite_x[i] & 0xFF;
    }
    RIA.addr0 = XRAM_ADDR(sprites[0].x_pos_px) + 1;
    for (uint8_t i = 0; i < NUM_SPRITES; i++) {
        RIA.rw0 = sprite_x[i] >> 8;
    }
    RIA.addr0 = XRAM_ADDR(sprites[0].y_pos_px);
    for (uint8_t i = 0; i < NUM_SPRITES; i++) {
        RIA.rw0 = sprite_y[i] & 0xFF;
    }
    RIA.addr0 = XRAM_ADDR(sprites[0].y_pos_px) + 1;
    for (uint8_t i = 0; i < NUM_SPRITES; i++) {
        RIA.rw0 = sprite_y[i] >> 8;
    }

    RIA.step0 = 1;
    for (uint8_t i = 0; i < NUM_SPRITES; i++) {
        if (sprite_image[i] < 0) {
            continue;
        }
        RIA.addr0 = XRAM_ADDR(sprites[i].xram_sprite_ptr);
        uint16_t addr = image_get_xram_addr(sprite_image[i], sprite_frame[i]);
        RIA.rw0 = addr & 0xFF;
        RIA.rw0 = addr >> 8;
    }

    // Non frame critical
    for (uint8_t i = 0; i < NUM_SPRITES; i++) {
        if (sprite_animation_timer_target[i] == 0 || sprite_image[i] < 0) {
            continue;
        }
        sprite_animation_timer[i]++;
        if (sprite_animation_timer[i] >= sprite_animation_timer_target[i]) {
            sprite_animation_timer[i] = 0;
            next_frame(i);
        }
    }
}

sprite_handle_t sprite_create(uint8_t plane) {
    uint8_t idx;
    for (idx = 0; idx < SPRITES_PER_PLANE; idx++) {
        if (sprite_ref_count[plane * SPRITES_PER_PLANE + idx] == 0) {
            break;
        }
    }
    if (idx == SPRITES_PER_PLANE) {
        return SPRITE_HANDLE_INV;
    }
    idx += plane * SPRITES_PER_PLANE;
    sprite_ref_count[idx] = 1;
    sprite_image[idx] = -1;
    sprite_frame[idx] = 0;
    sprite_animation_timer_target[idx] = 0;
    sprite_animation_timer[idx] = 0;
    sprite_x[idx] = HIDE_X;
    sprite_y[idx] = HIDE_Y;

    return idx;
}

void sprite_ref(sprite_handle_t h) {
    if (h == SPRITE_HANDLE_INV) {
        return;
    }
    sprite_ref_count[h]++;
}

void sprite_unref(sprite_handle_t h) {
    if (h == SPRITE_HANDLE_INV || sprite_ref_count[h] == 0) {
        return;
    }
    sprite_ref_count[h]--;
    if (sprite_ref_count[h] != 0) {
        return;
    }

    image_unref(sprite_image[h]);
    sprite_image[h] = -1;

    sprite_x[h] = HIDE_X;
    sprite_y[h] = HIDE_Y;
    sprite_frame[h] = 0;
    sprite_animation_dir[h] = 0;
    sprite_animation_timer_target[h] = 0;
}

void sprite_set_image(sprite_handle_t h, image_handle_t image,
                      bool reset_animation) {
    if (h < 0) {
        return;
    }

    uint8_t p = h / SPRITES_PER_PLANE;

    image_unref(sprite_image[h]);
    sprite_image[h] = -1;

    if (image >= 0) {
        if ((image_get_width_pow2(image) != plane_size_pow2[p]) ||
            (image_get_height_pow2(image) != plane_size_pow2[p])) {
            ERROR(
                "Cannot load image of size %ux%u in plane %u which has "
                "size "
                "%u",
                image_get_width(image), image_get_height(image),
                setbit(plane_size_pow2[p]));
            return;
        }

        if (image_get_bpp_pow2(image) != plane_bpp_pow2[p]) {
            ERROR("Cannot load image with bpp %u in plane %u which has bpp %u",
                  1 << image_get_bpp_pow2(image), p, plane_bpp_pow2[p]);
            return;
        }
        image_ref(image);
        sprite_image[h] = image;
        if (reset_animation) {
            sprite_frame[h] = 0;
            sprite_animation_timer[h] = 0;
            sprite_animation_dir[h] = 0;
        }

        uint16_t palette_xram_addr = image_get_default_palette_xram_addr(image);
        xram0_struct_set(XRAM_ADDR(sprites[h]), vga_mode5_sprite_t, palette_ptr,
                         palette_xram_addr);
    }
}

void sprite_set_position(sprite_handle_t h, int16_t x, int16_t y) {
    sprite_x[h] = x;
    sprite_y[h] = y;
}

void sprite_set_animation_speed(sprite_handle_t h, uint16_t frames) {
    sprite_animation_timer_target[h] = frames;
    sprite_animation_timer[h] = 0;
}
void sprite_set_animation_direction(sprite_handle_t h, uint8_t dir_mask) {
    sprite_animation_dir[h] = dir_mask;
}

void sprite_next_frame(sprite_handle_t h) { next_frame(h); }

uint8_t sprite_get_frame(sprite_handle_t h) { return sprite_frame[h]; }

void sprite_set_frame(sprite_handle_t h, uint8_t frame) {
    sprite_frame[h] = frame;
}

uint8_t sprite_get_num_frames(sprite_handle_t h) {
    return image_get_num_frames(sprite_image[h]);
}

void sprite_hide(sprite_handle_t h) { sprite_set_position(h, HIDE_X, HIDE_Y); }
