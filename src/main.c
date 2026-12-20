/*
 * SPDX-License-Identifier: MIT
 */
#include <inttypes.h>
#include <rp6502.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "char.h"
#include "debug.h"
#include "gamepad.h"
#include "image-loader.h"
#include "keyboard.h"
#include "map.h"
#include "mobs.h"
#include "player.h"
#include "ria.h"
#include "sprites.h"
#include "tile.h"
#include "usb_hid_keys.h"
#include "util.h"
#include "vga.h"
#include "xram.h"

typedef void (*isr_proc)(void);
void isr_handler(void);
#define ISR (*((isr_proc volatile*)0xFFFE))

#define PLAYER_HEALTH_STATUS_OFFSET (0)

#define FONT_COLOR_TRANSPARENT (0)
#define FONT_COLOR_RED (1)
#define FONT_COLOR_GREEN (2)
#define FONT_COLOR_YELLOW (3)
#define FONT_COLOR_BLUE (4)
#define FONT_COLOR_MAGENTA (5)
#define FONT_COLOR_CYAN (6)
#define FONT_COLOR_WHITE (7)
#define FONT_COLOR_GREY (8)
#define FONT_COLOR_BLACK (9)

#define TEXT_BOX_PAD_PX (3 * FONT_WIDTH_PX)

#define MAP_X (0)
#define MAP_WIDTH (SCREEN_WIDTH_PX)
#define MAP_Y (FONT_HEIGHT_PX * 2)
#define MAP_HEIGHT (SCREEN_HEIGHT_PX - FONT_HEIGHT_PX * 3)

#define TEXT_BOX_Y (MAP_Y + TEXT_BOX_PAD_PX)
#define TEXT_BOX_HEIGHT (MAP_HEIGHT - TEXT_BOX_PAD_PX * 2)
#define TEXT_BOX_X (MAP_X + TEXT_BOX_PAD_PX)
#define TEXT_BOX_WIDTH (MAP_WIDTH - TEXT_BOX_PAD_PX * 2)

static uint8_t average_frame_idle = 0;
static uint8_t min_frame_idle = 0xFF;
static char_handle_t text_box;
static xram_addr_t font_palette;
static map_handle_t map;

static void init_font_palette(void) {
    font_palette = xram_alloc(sizeof(uint16_t) * 16);
    RIA.addr0 = font_palette;
    RIA.step0 = 1;
    xram_write_16(0);
    xram_write_16(COLOR_FROM_RGB8(196, 0, 0) | COLOR_ALPHA_MASK);
    xram_write_16(COLOR_FROM_RGB8(0, 196, 0) | COLOR_ALPHA_MASK);
    xram_write_16(COLOR_FROM_RGB8(196, 196, 0) | COLOR_ALPHA_MASK);
    xram_write_16(COLOR_FROM_RGB8(0, 0, 196) | COLOR_ALPHA_MASK);
    xram_write_16(COLOR_FROM_RGB8(196, 0, 196) | COLOR_ALPHA_MASK);
    xram_write_16(COLOR_FROM_RGB8(0, 196, 196) | COLOR_ALPHA_MASK);
    xram_write_16(COLOR_FROM_RGB8(196, 196, 196) | COLOR_ALPHA_MASK);
    xram_write_16(COLOR_FROM_RGB8(78, 78, 78) | COLOR_ALPHA_MASK);
    xram_write_16(COLOR_FROM_RGB8(0, 0, 0) | COLOR_ALPHA_MASK);
    xram_write_16(0);
    xram_write_16(0);
    xram_write_16(0);
    xram_write_16(0);
    xram_write_16(0);
    xram_write_16(0);
}

static uint8_t wait_for_vsync(void) {
    static uint8_t last_vsync = 0;
    static int32_t total_elapsed = 0;

    if (last_vsync != RIA.vsync) {
        WARN("Missed vsync: %d, %d", last_vsync, RIA.vsync);
        last_vsync = RIA.vsync;
        return last_vsync;
    }

    int32_t start_ms = ria_attr_get(RIA_ATTR_CLK_RUN_MS);

    while (true) {
        uint8_t v = RIA.vsync;
        if (last_vsync != v) {
            last_vsync = v;
            break;
        }
    }

    int32_t elapsed = ria_attr_get(RIA_ATTR_CLK_RUN_MS) - start_ms;
    min_frame_idle = min(elapsed, min_frame_idle);
    total_elapsed += elapsed;
    if ((last_vsync & 0x3F) == 0) {
        average_frame_idle = total_elapsed / 64;
        // INFO("Average unused frame milliseconds: %u", average_frame_idle);
        total_elapsed = 0;
    }
    return last_vsync;
}

static bool exit_text_box_key(void) {
    return (key_is_pressed(HID_KEY_SPACEBAR) ||
            !!(gamepad_get_btn0(0) & RIA_GAMEPAD_BTN0_A));
}

static void show_text_box(char const* text) {
    char_fill(text_box, 0, char_get_length(text_box), ' ', FONT_COLOR_WHITE,
              FONT_COLOR_BLACK);
    char_write(text_box, 0, text, FONT_COLOR_WHITE, FONT_COLOR_BLACK);
    char_set_plane(text_box, 2, TEXT_BOX_Y, TEXT_BOX_Y + TEXT_BOX_HEIGHT - 1);

    // Wait for key release
    while (exit_text_box_key()) {
        gamepad_update();
        wait_for_vsync();
    }

    // Wait for key press
    while (true) {
        gamepad_update();
        if (exit_text_box_key()) {
            break;
        }
        wait_for_vsync();
    }

    // Wait for key release
    while (exit_text_box_key()) {
        gamepad_update();
        wait_for_vsync();
    }

    // Restore map drawing
    map_set_scanlines(map, MAP_Y, MAP_Y + MAP_HEIGHT - 1);
}

int main(void) {
    ISR = isr_handler;
    enable_interrupts();

    xram_init_heap();

    map_init();
    init_tiles();
    init_font();
    gamepad_init();
    mobs_init();

    // Enable keyboard
    xreg_ria_keyboard(XRAM_ADDR(keyboard));

    int ret = xreg_vga_canvas(VGA_CANVAS_320x240);
    if (ret != 0) {
        FATAL("VGA init failed %d");
        return 1;
    }
    init_sprite_plane(0, POW2_4, POW2_16, MAP_Y, MAP_Y + MAP_HEIGHT - 1);
    init_sprite_plane(1, POW2_4, POW2_16, MAP_Y, MAP_Y + MAP_HEIGHT - 1);

    map = map_config_create();
    if (map == MAP_HANDLE_INV) {
        FATAL("Unable to create map");
        return 1;
    }
    map_set_scanlines(map, MAP_Y, MAP_Y + MAP_HEIGHT - 1);
    map_set_pos(map, MAP_X, MAP_Y);
    map_load(map, "ROM:level_1");

    init_font_palette();
    char_handle_t char_0 = char_config_create(
        CHAR_BPP_4, SCREEN_WIDTH_PX / FONT_WIDTH_PX,
        SCREEN_HEIGHT_PX / FONT_HEIGHT_PX, 0, 0, font_palette);
    char_set_plane(char_0, 0, 0, FONT_HEIGHT_PX * 2);

    char_handle_t char_1 = char_config_create(
        CHAR_BPP_4, SCREEN_WIDTH_PX / FONT_WIDTH_PX,
        SCREEN_HEIGHT_PX / FONT_HEIGHT_PX, 0, 0, font_palette);
    char_set_plane(char_1, 1, 0, FONT_HEIGHT_PX * 2);

    char_handle_t char_debug =
        char_config_create(CHAR_BPP_4, SCREEN_WIDTH_PX / FONT_WIDTH_PX, 1, 0,
                           SCREEN_HEIGHT_PX - FONT_HEIGHT_PX, font_palette);
    char_set_plane(char_debug, 2, SCREEN_HEIGHT_PX - FONT_HEIGHT_PX, 0);

    text_box = char_config_create(CHAR_BPP_4, TEXT_BOX_WIDTH / FONT_WIDTH_PX,
                                  TEXT_BOX_HEIGHT / FONT_HEIGHT_PX, TEXT_BOX_X,
                                  TEXT_BOX_Y, font_palette);

    player_init();
    player_set_pos(map_get_width_px(map) / 2, map_get_height_px(map) / 2);

    // Heap debugging
    uint16_t heap_total;
    uint16_t heap_free;
    uint16_t heap_unused_blocks;
    char heap_usage_buf[24];
    xram_heap_usage(&heap_total, &heap_free, &heap_unused_blocks);
    snprintf(heap_usage_buf, sizeof(heap_usage_buf), "Free: %u/%u/%u",
             heap_free, heap_total, heap_unused_blocks);
    heap_usage_buf[sizeof(heap_usage_buf) - 1] = '\0';

    char_write(char_debug, 0, heap_usage_buf, FONT_COLOR_WHITE,
               FONT_COLOR_TRANSPARENT);

    bool inspect = false;

    while (true) {
        update_sprites();
        map_update();
        gamepad_update();
        mobs_update();
        player_update(map);
        for (uint8_t i = 0; i < PLAYER_MAX_HEALTH / 2; i++) {
            if (player_get_health() >= (i + 1) * 2) {
                char_put(char_1, PLAYER_HEALTH_STATUS_OFFSET + i, '\x01',
                         FONT_COLOR_RED, FONT_COLOR_TRANSPARENT);
            } else if (player_get_health() >= (i + 1) * 2 - 1) {
                char_put(char_1, PLAYER_HEALTH_STATUS_OFFSET + i, '\x02',
                         FONT_COLOR_RED, FONT_COLOR_TRANSPARENT);
            } else {
                char_put(char_1, PLAYER_HEALTH_STATUS_OFFSET + i, ' ',
                         FONT_COLOR_RED, FONT_COLOR_TRANSPARENT);
            }
            if (player_get_full_health() >= (i + 1) * 2) {
                char_put(char_0, PLAYER_HEALTH_STATUS_OFFSET + i, '\x01',
                         FONT_COLOR_GREY, FONT_COLOR_TRANSPARENT);
            } else {
                char_put(char_0, PLAYER_HEALTH_STATUS_OFFSET + i, ' ',
                         FONT_COLOR_RED, FONT_COLOR_TRANSPARENT);
            }
        }
        if (key_is_pressed(HID_KEY_N) ||
            (gamepad_get_btn0(0) & RIA_GAMEPAD_BTN0_B)) {
            if (!inspect) {
                inspect = true;
                int16_t inspect_map_x;
                int16_t inspect_map_y;
                player_get_inspect(&inspect_map_x, &inspect_map_y);
                uint8_t tile_x = map_x_to_tile_x(map, inspect_map_x);
                uint8_t tile_y = map_y_to_tile_y(map, inspect_map_y);
                char buf[256];
                if (map_get_tile_text(map, tile_x, tile_y, buf, sizeof(buf))) {
                    show_text_box(buf);
                }
            }

        } else {
            inspect = false;
        }

        if (player_get_health() == 0) {
            show_text_box("GAME OVER");
        }

        uint8_t last_vsync = wait_for_vsync();
        if ((last_vsync & 0x3F) == 0) {
            char buf[8];
            snprintf(buf, sizeof(buf), "%u/%u    ", average_frame_idle,
                     min_frame_idle);
            char_write(char_debug,
                       char_get_width_chars(char_debug) - (sizeof(buf) - 1),
                       buf, FONT_COLOR_WHITE, FONT_COLOR_TRANSPARENT);
            min_frame_idle = 0xFF;
        }
    }

    return 0;
}

