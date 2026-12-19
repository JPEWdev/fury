/*
 * SPDX-License-Identifier: MIT
 */

#include "map.h"

#include <fcntl.h>
#include <string.h>
#include <unistd.h>

#include "debug.h"
#include "mobs.h"
#include "xram.h"

#ifndef SEEK_SET
#define SEEK_SET (0)
#endif

#define FN_LEN (31)

struct segment {
    uint16_t offset;
    uint16_t size;
} __attribute__((packed));

struct mob {
    uint8_t type;
    struct mob_create_args args;
};

struct map_header {
    uint8_t bpp_pow2;
    uint8_t tile_dim_pow2;
    uint8_t num_tiles;
    uint8_t map_tile_width;
    uint8_t map_tile_height;
    uint8_t num_frames;
    char txt_file[FN_LEN];
    struct segment palette;
    struct segment tiles;
    struct segment attributes;
    struct segment mobs;
} __attribute__((packed));

struct txt_header {
    uint8_t num_txt;
} __attribute__((packed));

#define MAX_MAP_CONFIGS (1)

#define MAX_MAP_WIDTH (64)
#define MAX_MAP_HEIGHT (64)

#define FLAG_IN_USE _BV(0)
#define FLAG_16x16 _BV(1)

#define MAX_FRAMES (2)
#define ANIMATION_FRAMES (60)

static uint8_t map_flags[MAX_MAP_CONFIGS];
static xram_addr_t map_data_xram_addr[MAX_MAP_CONFIGS][VGA_NUM_PLANES]
                                     [MAX_FRAMES];
static xram_addr_t map_tile_xram_addr[MAX_MAP_CONFIGS];
static xram_addr_t map_palette_xram_addr[MAX_MAP_CONFIGS];
static xram_addr_t map_config_xram_addr[MAX_MAP_CONFIGS];
static uint8_t map_num_frames[MAX_MAP_CONFIGS];
static uint8_t map_current_frame[MAX_MAP_CONFIGS];
static uint8_t map_animation_counter[MAX_MAP_CONFIGS];
static uint16_t map_first_scanline[MAX_MAP_CONFIGS];
static uint16_t map_last_scanline[MAX_MAP_CONFIGS];
static uint16_t map_xreg_config[MAX_MAP_CONFIGS];
static int16_t map_x_pos[MAX_MAP_CONFIGS];
static int16_t map_y_pos[MAX_MAP_CONFIGS];
static uint8_t map_attr[MAX_MAP_CONFIGS][MAX_MAP_HEIGHT][MAX_MAP_WIDTH];
static uint8_t map_height_tile[MAX_MAP_CONFIGS];
static uint8_t map_width_tile[MAX_MAP_CONFIGS];
static uint16_t map_width_px[MAX_MAP_CONFIGS];
static uint16_t map_height_px[MAX_MAP_CONFIGS];
static uint8_t map_width_tile[MAX_MAP_CONFIGS];
static uint8_t map_height_tile[MAX_MAP_CONFIGS];
static char map_txt_file[MAX_MAP_CONFIGS][FN_LEN + 1];

static void set_planes(map_handle_t h) {
    if ((!map_first_scanline[h] && !map_last_scanline[h]) ||
        !map_config_xram_addr[h]) {
        return;
    }

    for (uint8_t p = 0; p < VGA_NUM_PLANES; p++) {
        xreg_vga_mode(VGA_MODE_TILE, map_xreg_config[h],
                      map_config_xram_addr[h] + p * sizeof(vga_mode2_config_t),
                      p, map_first_scanline[h], map_last_scanline[h]);
    }
}

void map_init(void) {}

void map_update(void) {
    RIA.step0 = sizeof(vga_mode2_config_t);

    for (uint8_t h = 0; h < MAX_MAP_CONFIGS; h++) {
        if ((map_flags[h] & FLAG_IN_USE) == 0) {
            continue;
        }

        RIA.addr0 =
            map_config_xram_addr[h] + offsetof(vga_mode2_config_t, x_pos_px);
        for (uint8_t p = 0; p < VGA_NUM_PLANES; p++) {
            xram_write_8(map_x_pos[h] & 0xFF);
        }

        RIA.addr0 = map_config_xram_addr[h] +
                    offsetof(vga_mode2_config_t, x_pos_px) + 1;
        for (uint8_t p = 0; p < VGA_NUM_PLANES; p++) {
            xram_write_8((map_x_pos[h] >> 8) & 0xFF);
        }

        RIA.addr0 =
            map_config_xram_addr[h] + offsetof(vga_mode2_config_t, y_pos_px);
        for (uint8_t p = 0; p < VGA_NUM_PLANES; p++) {
            xram_write_8(map_y_pos[h] & 0xFF);
        }

        RIA.addr0 = map_config_xram_addr[h] +
                    offsetof(vga_mode2_config_t, y_pos_px) + 1;
        for (uint8_t p = 0; p < VGA_NUM_PLANES; p++) {
            xram_write_8((map_y_pos[h] >> 8) & 0xFF);
        }

        RIA.addr0 = map_config_xram_addr[h] +
                    offsetof(vga_mode2_config_t, xram_data_ptr);
        for (uint8_t p = 0; p < VGA_NUM_PLANES; p++) {
            xram_write_8(map_data_xram_addr[h][p][map_current_frame[h]] & 0xFF);
        }

        RIA.addr0 = map_config_xram_addr[h] +
                    offsetof(vga_mode2_config_t, xram_data_ptr) + 1;
        for (uint8_t p = 0; p < VGA_NUM_PLANES; p++) {
            xram_write_8((map_data_xram_addr[h][p][map_current_frame[h]] >> 8) &
                         0xFF);
        }

        map_animation_counter[h]--;
        if (map_animation_counter[h] == 0) {
            map_current_frame[h]++;
            if (map_current_frame[h] >= map_num_frames[h]) {
                map_current_frame[h] = 0;
            }
            map_animation_counter[h] = ANIMATION_FRAMES;
        }
    }
}

static xram_addr_t read_segment_xram(int fd, struct segment const* s) {
    if (s->size == 0) {
        return 0;
    }
    xram_addr_t addr = xram_alloc(s->size);
    if (!addr) {
        FATAL("Cannot allocate memory");
        return 0;
    }

    f_lseek(s->offset, SEEK_SET, fd);
    read_xram(addr, s->size, fd);
    return addr;
}

void map_load(map_handle_t h, char const* filename) {
    int fd = -1;
    for (uint8_t plane = 0; plane < VGA_NUM_PLANES; plane++) {
        for (uint8_t frame = 0; frame < MAX_FRAMES; frame++) {
            xram_free(map_data_xram_addr[h][plane][frame]);
            map_data_xram_addr[h][plane][frame] = 0;
        }
    }
    xram_free(map_tile_xram_addr[h]);
    map_tile_xram_addr[h] = 0;

    xram_free(map_palette_xram_addr[h]);
    map_palette_xram_addr[h] = 0;

    mob_destroy_by_map(h);

    fd = open(filename, O_RDONLY);
    if (fd < 0) {
        FATAL("Unable to open %s", filename);
        goto done;
    }

    struct map_header hdr;

    if (read(fd, &hdr, sizeof(hdr)) < sizeof(hdr)) {
        FATAL("Error reading map header");
        goto done;
    }

    memcpy(map_txt_file[h], hdr.txt_file, sizeof(hdr.txt_file));
    map_txt_file[h][sizeof(map_txt_file) - 1] = '\0';

    map_num_frames[h] = min(hdr.num_frames, MAX_FRAMES);
    map_width_tile[h] = hdr.map_tile_width;
    map_height_tile[h] = hdr.map_tile_height;

    map_palette_xram_addr[h] = read_segment_xram(fd, &hdr.palette);
    if (!map_palette_xram_addr[h]) {
        map_palette_xram_addr[h] = 0xFFFF;
    }
    map_tile_xram_addr[h] = read_segment_xram(fd, &hdr.tiles);

    f_lseek(hdr.attributes.offset, SEEK_SET, fd);
    for (uint8_t row = 0; row < hdr.map_tile_height; row++) {
        read(fd, map_attr[h][row], hdr.map_tile_width);
    }

    struct segment frames[MAX_FRAMES][VGA_NUM_PLANES];
    f_lseek(sizeof(hdr), SEEK_SET, fd);
    read(fd, frames,
         VGA_NUM_PLANES * map_num_frames[h] * sizeof(struct segment));

    for (uint8_t frame = 0; frame < map_num_frames[h]; frame++) {
        for (uint8_t plane = 0; plane < VGA_NUM_PLANES; plane++) {
            map_data_xram_addr[h][plane][frame] =
                read_segment_xram(fd, &frames[frame][plane]);
        }
    }

    // Setup Map Configs
    RIA.step0 = 1;
    RIA.addr0 = map_config_xram_addr[h];
    for (uint8_t p = 0; p < VGA_NUM_PLANES; p++) {
        xram_write_8(0);  // x_wrap
        xram_write_8(0);  // y_wrap
        xram_write_16(map_x_pos[h]);
        xram_write_16(map_y_pos[h]);
        xram_write_16(hdr.map_tile_width);
        xram_write_16(hdr.map_tile_height);
        xram_write_16(map_data_xram_addr[h][p][0]);
        xram_write_16(map_palette_xram_addr[h]);
        xram_write_16(map_tile_xram_addr[h]);
    }

    map_xreg_config[h] = hdr.bpp_pow2;

    map_flags[h] &= ~FLAG_16x16;
    if (hdr.tile_dim_pow2 == POW2_16) {
        map_xreg_config[h] |= VGA_MODE2_SIZE_16x16;
        map_flags[h] |= FLAG_16x16;
    } else {
        map_xreg_config[h] |= VGA_MODE2_SIZE_8x8;
    }

    map_width_tile[h] = hdr.map_tile_width;
    map_height_tile[h] = hdr.map_tile_height;
    map_width_px[h] = hdr.map_tile_width << hdr.tile_dim_pow2;
    map_height_px[h] = hdr.map_tile_height << hdr.tile_dim_pow2;

    map_current_frame[h] = 0;
    map_animation_counter[h] = ANIMATION_FRAMES;

    set_planes(h);

    f_lseek(hdr.mobs.offset, SEEK_SET, fd);
    for (uint16_t sz = 0; sz < hdr.mobs.size; sz += sizeof(struct mob)) {
        struct mob mob;
        read(fd, &mob, sizeof(mob));
        mob_create(mob.type, h, &mob.args);
    }

done:
    if (fd >= 0) {
        close(fd);
    }
}

map_handle_t map_config_create(void) {
    map_handle_t h = MAP_HANDLE_INV;
    for (h = 0; h < MAX_MAP_CONFIGS; h++) {
        if ((map_flags[h] & FLAG_IN_USE) == 0) {
            break;
        }
    }
    if (h >= MAX_MAP_CONFIGS) {
        return MAP_HANDLE_INV;
    }

    xram_addr_t config =
        xram_zalloc(sizeof(vga_mode2_config_t) * VGA_NUM_PLANES);
    if (!config) {
        return MAP_HANDLE_INV;
    }

    map_flags[h] = FLAG_IN_USE;
    for (uint8_t plane = 0; plane < VGA_NUM_PLANES; plane++) {
        for (uint8_t frame = 0; frame < MAX_FRAMES; frame++) {
            map_data_xram_addr[h][plane][frame] = 0;
        }
    }
    map_config_xram_addr[h] = config;
    map_first_scanline[h] = 0;
    map_last_scanline[h] = 0;
    map_num_frames[h] = 0;
    map_current_frame[h] = 0;

    return h;
}

void map_set_scanlines(map_handle_t h, uint16_t first_scanline,
                       uint16_t last_scanline) {
    map_first_scanline[h] = first_scanline;
    map_last_scanline[h] = last_scanline;
    set_planes(h);
}

void map_set_pos(map_handle_t h, int16_t x, int16_t y) {
    map_x_pos[h] = x;
    map_y_pos[h] = y;
}

uint8_t map_get_height_tile(map_handle_t h) { return map_height_tile[h]; }

uint8_t map_get_width_tile(map_handle_t h) { return map_width_tile[h]; }

uint16_t map_get_height_px(map_handle_t h) { return map_height_px[h]; }

uint16_t map_get_width_px(map_handle_t h) { return map_width_px[h]; }

map_tile_attr_t map_get_attr(map_handle_t h, uint8_t tile_x, uint8_t tile_y) {
    if (tile_x >= map_width_tile[h] || tile_y >= map_height_tile[h]) {
        return MAP_ATTR_NONE;
    }
    return map_attr[h][tile_y][tile_x];
}

bool map_is_passable(map_handle_t h, uint8_t tile_x, uint8_t tile_y) {
    return map_get_attr(h, tile_x, tile_y) == 0;
}

int16_t screen_x_to_map_x(map_handle_t h, int16_t x) {
    return x - map_x_pos[h];
}

int16_t screen_y_to_map_y(map_handle_t h, int16_t y) {
    return y - map_y_pos[h];
}

int16_t map_x_to_screen_x(map_handle_t h, int16_t map_x) {
    return map_x_pos[h] + map_x;
}

int16_t map_y_to_screen_y(map_handle_t h, int16_t map_y) {
    return map_y_pos[h] + map_y;
}

uint8_t map_x_to_tile_x(map_handle_t h, int16_t map_x) {
    if (map_flags[h] & FLAG_16x16) {
        return map_x / 16;
    }
    return map_x / 8;
}

uint8_t map_y_to_tile_y(map_handle_t h, int16_t map_y) {
    if (map_flags[h] & FLAG_16x16) {
        return map_y / 16;
    }
    return map_y / 8;
}

uint8_t map_tile_dim(map_handle_t h) {
    if (map_flags[h] & FLAG_16x16) {
        return 16;
    }
    return 8;
}

int16_t map_tile_x_to_x(map_handle_t h, uint8_t tile_x) {
    if (map_flags[h] & FLAG_16x16) {
        return tile_x * 16;
    }
    return tile_x * 8;
}

int16_t map_tile_y_to_y(map_handle_t h, uint8_t tile_y) {
    if (map_flags[h] & FLAG_16x16) {
        return tile_y * 16;
    }
    return tile_y * 8;
}

int16_t map_tile_x_center(map_handle_t h, uint8_t tile_x) {
    if (map_flags[h] & FLAG_16x16) {
        return tile_x * 16 + 8;
    }
    return tile_x * 8 + 4;
}

int16_t map_tile_y_center(map_handle_t h, uint8_t tile_y) {
    if (map_flags[h] & FLAG_16x16) {
        return tile_y * 16 + 8;
    }
    return tile_y * 8 + 4;
}

void map_center(map_handle_t h, int16_t map_x, int16_t map_y) {
    int16_t last_scanline = map_last_scanline[h];
    if (last_scanline == 0) {
        last_scanline = SCREEN_HEIGHT_PX - 1;
    }

    int16_t view_height = 1 + last_scanline - map_first_scanline[h];

    int16_t new_y = ((view_height / 2) - map_y) + map_first_scanline[h];
    new_y = max(new_y, last_scanline - (int16_t)map_height_px[h]);
    new_y = min(new_y, (int16_t)map_first_scanline[h]);

    int16_t new_x = SCREEN_WIDTH_PX / 2 - map_x;
    new_x = max(new_x, SCREEN_WIDTH_PX - (int16_t)map_width_px[h]);
    new_x = min(new_x, 0);

    map_set_pos(h, new_x, new_y);
}

void map_read_text(map_handle_t h, uint8_t idx, char* buf, size_t len) {
    if (len == 0) {
        return;
    }

    buf[0] = 0;

    int fd = open(map_txt_file[h], O_RDONLY);
    if (fd < 0) {
        FATAL("Unable to open %s", map_txt_file[h]);
        goto done;
    }

    struct txt_header hdr = {0};
    read(fd, &hdr, sizeof(hdr));
    if (idx >= hdr.num_txt) {
        WARN("Invalid text index %u", idx);
        goto done;
    }

    f_lseek(sizeof(hdr) + sizeof(struct segment) * idx, SEEK_SET, fd);

    struct segment s;
    read(fd, &s, sizeof(s));

    size_t sz = min(len - 1, s.size);
    f_lseek(s.offset, SEEK_SET, fd);
    read(fd, buf, sz);
    buf[sz] = '\0';

done:
    if (fd >= 0) {
        close(fd);
    }
}

bool map_get_tile_text(map_handle_t h, uint8_t tile_x, uint8_t tile_y,
                       char* buf, size_t len) {
    map_tile_attr_t attr = map_get_attr(h, tile_x, tile_y);
    uint8_t idx;
    switch (attr) {
        case MAP_ATTR_TXT_1:
            idx = 0;
            break;
        default:
            return false;
    }

    map_read_text(h, idx, buf, len);
    return true;
}
