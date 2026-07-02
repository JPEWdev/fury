/*
 * SPDX-License-Identifier: MIT
 */

#include "image-loader.h"

#include <fcntl.h>
#include <rp6502.h>
#include <stdio.h>
#include <unistd.h>

#include "debug.h"
#include "palette.h"
#include "util.h"
#include "xram.h"

#define MAX_IMAGES (64)
#define MAX_FRAMES (4)

struct image_header {
    uint8_t width_pow2;
    uint8_t height_pow2;
    uint8_t bpp_pow2;
    uint8_t num_frames;
    char default_palette[60];
};

static uint8_t image_ref_count[MAX_IMAGES];
static uint8_t image_num_frames[MAX_IMAGES];
static uint8_t image_width_pow2[MAX_IMAGES];
static uint8_t image_height_pow2[MAX_IMAGES];
static uint8_t image_bpp_pow2[MAX_IMAGES];
static uint16_t image_xram_addr[MAX_IMAGES][MAX_FRAMES];
static palette_handle_t image_default_palette[MAX_IMAGES];
static char const* image_name[MAX_IMAGES];

uint8_t image_get_width_pow2(image_handle_t idx) {
    return image_width_pow2[idx];
}

uint8_t image_get_height_pow2(image_handle_t idx) {
    return image_height_pow2[idx];
}

uint8_t image_get_width(image_handle_t idx) {
    return setbit(image_width_pow2[idx]);
}

uint8_t image_get_height(image_handle_t idx) {
    return setbit(image_height_pow2[idx]);
}

uint8_t image_get_num_frames(image_handle_t idx) {
    return image_num_frames[idx];
}
uint8_t image_get_bpp_pow2(image_handle_t idx) { return image_bpp_pow2[idx]; }

uint16_t image_get_xram_addr(image_handle_t idx, uint8_t frame) {
    return image_xram_addr[idx][frame];
}

palette_handle_t image_get_default_palette(image_handle_t idx) {
    palette_handle_t h = image_default_palette[idx];
    palette_ref(h);
    return h;
}

xram_addr_t image_get_default_palette_xram_addr(image_handle_t idx) {
    return palette_get_xram_addr(image_default_palette[idx]);
}

void init_image_loader(void) {
    for (uint8_t i = 0; i < MAX_IMAGES; i++) {
        image_default_palette[i] = INV_PALETTE_HANDLE;
    }
}

/**
 * @brief Load an image file by name
 *
 * Loads the image from the provided file name. The name must be a static
 * constant. If the image is already loaded, a new reference to it will be
 * returned.
 *
 * @returns The image handle, or -1 on error
 */
image_handle_t image_load(char const* name, enum image_mode mode) {
    image_handle_t idx = 0;
    int fd = -1;

    for (idx = 0; idx < MAX_IMAGES; idx++) {
        if (image_name[idx] == name && image_ref_count[idx] > 0) {
            TRACE("Image %s already loaded. Returning a new reference", name);
            image_ref_count[idx]++;
            return idx;
        }
    }

    for (idx = 0; idx < MAX_IMAGES; idx++) {
        if (image_ref_count[idx] == 0) {
            break;
        }
    }
    if (idx == MAX_IMAGES) {
        ERROR("Unable to allocate more images");
        idx = -1;
        goto done;
    }

    fd = open(name, O_RDONLY);
    if (fd < 0) {
        ERROR("Unable to open %s", name);
        idx = -1;
        goto done;
    }

    struct image_header hdr;
    if (read(fd, &hdr, sizeof(hdr)) < sizeof(hdr)) {
        ERROR("Error reading image header");
        idx = -1;
        goto done;
    }

    image_width_pow2[idx] = hdr.width_pow2;
    image_height_pow2[idx] = hdr.height_pow2;
    image_bpp_pow2[idx] = hdr.bpp_pow2;

    uint16_t frame_size =
        1 << (hdr.width_pow2 + hdr.height_pow2 + hdr.bpp_pow2 - 3);

    switch (mode) {
        case IMAGE_MODE_SPRITE: {
            image_num_frames[idx] = min(hdr.num_frames, MAX_FRAMES);

            for (uint8_t i = 0; i < image_num_frames[idx]; i++) {
                image_xram_addr[idx][i] = xram_alloc(frame_size);
                if (image_xram_addr[idx][i]) {
                    read_xram(image_xram_addr[idx][i], frame_size, fd);
                }
            }
            break;
        }

        case IMAGE_MODE_FONT: {
            image_num_frames[idx] = 1;

            if (hdr.bpp_pow2 != 0) {
                // Only 1 bpp is allowed for fonts
                goto done;
            }

            // Width is fixed at 256
            uint16_t total_size = 256 * (1 << hdr.height_pow2);
            image_xram_addr[idx][0] = xram_alloc(total_size);
            if (image_xram_addr[idx][0]) {
                uint16_t xram_addr = image_xram_addr[idx][0];
                for (uint8_t i = 0; i < hdr.num_frames; i++, xram_addr++) {
                    for (uint8_t h = 0; h < setbit(hdr.height_pow2); h++) {
                        read_xram(xram_addr + h * 256, 1, fd);
                    }
                }
            }
            break;
        }

        case IMAGE_MODE_TILE: {
            image_num_frames[idx] = 1;

            uint16_t total_size = frame_size * hdr.num_frames;
            image_xram_addr[idx][0] = xram_alloc(total_size);
            if (image_xram_addr[idx][0] != 0xFFFF) {
                uint16_t xram_addr = image_xram_addr[idx][0];
                for (uint8_t i = 0; i < hdr.num_frames;
                     i++, xram_addr += frame_size) {
                    read_xram(xram_addr, frame_size, fd);
                }
            }
            break;
        }
    }

    if (hdr.default_palette[0]) {
        image_default_palette[idx] = palette_load(hdr.default_palette);
    }

    image_ref_count[idx] = 1;

done:
    if (fd >= 0) {
        close(fd);
    }
    return idx;
}

void image_ref(image_handle_t idx) {
    if (idx < 0) {
        return;
    }
    image_ref_count[idx]++;
}

/**
 * @brief Release image reference
 *
 * Releases a reference to an image. If this is the last reference, the image
 * is freed
 */
void image_unref(image_handle_t idx) {
    if (idx < 0 || image_ref_count[idx] == 0) {
        return;
    }
    image_ref_count[idx]--;
    if (image_ref_count[idx] != 0) {
        return;
    }

    for (uint8_t i = 0; i < image_num_frames[idx]; i++) {
        xram_free(image_xram_addr[idx][i]);
        image_xram_addr[idx][i] = 0;
    }
    palette_unref(image_default_palette[idx]);
    image_default_palette[idx] = INV_PALETTE_HANDLE;
}
