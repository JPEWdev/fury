/*
 * SPDX-License-Identifier: MIT
 */

#include "palette.h"

#include <fcntl.h>
#include <rp6502.h>
#include <unistd.h>

#include "debug.h"
#include "xram.h"

#ifndef SEEK_CUR
#define SEEK_CUR (1)
#endif

#define MAX_PALETTES (10)

struct palette_header {
    uint8_t bpp_pow2;
};

static uint8_t palette_ref_count[MAX_PALETTES];
static uint8_t palette_bpp_pow2[MAX_PALETTES];
static xram_addr_t palette_xram_addr[MAX_PALETTES];

xram_addr_t palette_get_xram_addr(palette_handle_t h) {
    if (h == INV_PALETTE_HANDLE) {
        return 0xFFFF;
    }
    return palette_xram_addr[h];
}

void palette_ref(palette_handle_t h) {
    if (h != INV_PALETTE_HANDLE) {
        palette_ref_count[h]++;
    }
}

void palette_unref(palette_handle_t h) {
    if (h == INV_PALETTE_HANDLE) {
        return;
    }

    if (!palette_ref_count[h]) {
        FATAL("Bad palette handle %d", h);
        return;
    }
    palette_ref_count[h]--;
    if (palette_ref_count[h]) {
        return;
    }

    xram_free(palette_xram_addr[h]);
    palette_xram_addr[h] = 0;
}

palette_handle_t palette_load(char const* name) {
    palette_handle_t h = 0;
    int fd = -1;
    for (h = 0; h < MAX_PALETTES; h++) {
        if (palette_ref_count[h] == 0) {
            break;
        }
    }
    if (h == MAX_PALETTES) {
        h = INV_PALETTE_HANDLE;
        goto done;
    }

    fd = open(name, O_RDONLY);
    if (fd < 0) {
        ERROR("Unable to open %s", name);
        h = INV_PALETTE_HANDLE;
        goto done;
    }

    struct palette_header hdr;
    if (read(fd, &hdr, sizeof(hdr)) < sizeof(hdr)) {
        ERROR("Error reading image header");
        h = INV_PALETTE_HANDLE;
        goto done;
    }

    uint16_t palette_size = 3 * (1 << (1 << hdr.bpp_pow2));

    xram_addr_t addr = xram_zalloc(palette_size);
    if (!addr) {
        h = INV_PALETTE_HANDLE;
        goto done;
    }
    read_xram(addr, palette_size, fd);

    // Check for duplicate palettes
    for (uint8_t i = 0; i < MAX_PALETTES; i++) {
        if (palette_ref_count[i] && palette_bpp_pow2[i] == hdr.bpp_pow2) {
            if (xram_memcmp(palette_xram_addr[i], addr, palette_size) == 0) {
                h = i;
                palette_ref_count[i]++;
                xram_free(addr);
                goto done;
            }
        }
    }

    palette_ref_count[h] = 1;
    palette_bpp_pow2[h] = hdr.bpp_pow2;
    palette_xram_addr[h] = addr;

done:
    if (fd >= 0) {
        close(fd);
    }
    return h;
}
