/*
 * SPDX-License-Identifier: MIT
 */
#include "xram.h"

#include "debug.h"

#define MAX_BLOCKS (255)

typedef uint8_t block_idx_t;
#define INV_BLOCK ((block_idx_t)(-1))

_Static_assert(INV_BLOCK >= MAX_BLOCKS, "INV_BLOCK is not valid");

enum {
    STATE_UNUSED = 0,
    STATE_FREE = _BV(0),
    STATE_IN_USE = _BV(1),
};

#define MIN_BLOCK_SIZE_POW2 (3)
#define MIN_BLOCK_SIZE _BV(MIN_BLOCK_SIZE_POW2)

#define HEAP_SIZE (65536 - offsetof(struct xram, heap))

static uint8_t block_state[MAX_BLOCKS];
static uint8_t block_order[MAX_BLOCKS];
static uint16_t block_offset[MAX_BLOCKS];

_Static_assert(HEAP_SIZE <= 1UL << (MIN_BLOCK_SIZE_POW2 + 256),
               "XRAM heap is too large");

_Static_assert(XRAM_ADDR(heap) != 0, "XRAM heap cannot be at address 0");

static uint16_t addr_to_offset(xram_addr_t addr) {
    return addr - XRAM_ADDR(heap);
}

static xram_addr_t offset_to_addr(uint16_t offset) {
    return offset + XRAM_ADDR(heap);
}

static block_idx_t find_block(uint8_t state, uint16_t offset) {
    if (offset >= HEAP_SIZE) {
        return MAX_BLOCKS;
    }

    for (block_idx_t idx = 0; idx < MAX_BLOCKS; idx++) {
        if (block_state[idx] == state && block_offset[idx] == offset) {
            return idx;
        }
    }
    return MAX_BLOCKS;
}

static uint32_t size_from_order(uint8_t order) {
    return (1ULL << order) * MIN_BLOCK_SIZE;
}

static uint8_t calc_block_order(uint16_t size) {
    uint8_t order = 0;
    while (size_from_order(order) < size) {
        order++;
    }
    if (size_from_order(order) > size && order) {
        order--;
    }
    return order;
}

static uint8_t size_to_blocks(uint8_t size_pow2) {
    if (size_pow2 <= MIN_BLOCK_SIZE_POW2) {
        return 1;
    }
    return size_pow2 - MIN_BLOCK_SIZE_POW2;
}

void xram_init_heap(void) {
    uint16_t offset = 0;
    block_idx_t idx = 0;
    while (HEAP_SIZE - offset > MIN_BLOCK_SIZE) {
        block_order[idx] = calc_block_order(HEAP_SIZE - offset);
        if (!block_order[idx]) {
            break;
        }
        block_state[idx] = STATE_FREE;
        block_offset[idx] = offset;
        TRACE("Prepared block %u with size %lu at 0x%04X", idx,
              size_from_order(block_order[idx]), offset + XRAM_ADDR(heap));
        offset += size_from_order(block_order[idx]);
        idx++;
    }
    TRACE("Image loader initialized with %u bytes", offset);
}

static xram_addr_t alloc_blocks_pow2(uint8_t blocks_pow2) {
    block_idx_t idx = INV_BLOCK;
    for (block_idx_t i = 0; i < MAX_BLOCKS; i++) {
        if (block_state[i] != STATE_FREE) {
            // Block is not free
            continue;
        }
        if (block_order[i] < blocks_pow2) {
            // Too small
            continue;
        }
        if (idx == INV_BLOCK) {
            // First valid block seen
            idx = i;
            continue;
        }
        if (block_order[i] < block_order[idx]) {
            // Prefer to split smaller blocks over larger ones
            idx = i;
            continue;
        }
        if (block_offset[i] < block_offset[idx]) {
            // Prefer lower addresses (for defragment)
            idx = i;
            continue;
        }
    }
    if (idx == INV_BLOCK) {
        return 0;
    }

    while (block_order[idx] > blocks_pow2) {
        TRACE("Block is too large (%u blocks) and will be split",
              1 << block_order[idx]);
        // The block needs split. Find an unused block
        block_idx_t new_idx;
        for (new_idx = 0; new_idx < MAX_BLOCKS; new_idx++) {
            if (block_state[new_idx] == STATE_UNUSED) {
                break;
            }
        }
        if (new_idx == MAX_BLOCKS) {
            // No new blocks can be allocated. Return this block, even though
            // it is too large
            WARN("Out of blocks");
            break;
        }
        block_order[idx]--;

        block_state[new_idx] = STATE_FREE;
        block_order[new_idx] = block_order[idx];
        block_offset[new_idx] =
            block_offset[idx] ^ size_from_order(block_order[idx]);

        TRACE("Split 0x%04X -> 0x%04X (now %u blocks)", block_offset[idx],
              block_offset[new_idx], 1 << block_order[idx]);
    }

    block_state[idx] = STATE_IN_USE;
    return offset_to_addr(block_offset[idx]);
}

xram_addr_t xram_alloc_pow2(uint8_t size_pow2) {
    uint8_t blocks_pow2 = size_to_blocks(size_pow2);

    TRACE("Allocating block of size %u bytes (%u blocks)", 1 << size_pow2,
          1 << blocks_pow2);

    return alloc_blocks_pow2(blocks_pow2);
}

static uint8_t next_pow2(uint16_t size) {
    // Find the next highest power of 2
    size--;
    size |= size >> 1;
    size |= size >> 2;
    size |= size >> 4;
    size |= size >> 8;
    size++;

    uint8_t size_pow2 = 0;
    while (size >>= 1) {
        size_pow2++;
    }
    return size_pow2;
}

xram_addr_t xram_alloc(uint16_t size) {
    return xram_alloc_pow2(next_pow2(size));
}

xram_addr_t xram_zalloc_pow2(uint8_t size_pow2) {
    xram_addr_t addr = xram_alloc_pow2(size_pow2);
    if (addr) {
        xram_memset(addr, 0, 1 << size_pow2);
    }
    return addr;
}

xram_addr_t xram_zalloc(uint16_t size) {
    return xram_zalloc_pow2(next_pow2(size));
}

void xram_free(xram_addr_t addr) {
    if (!addr) {
        return;
    }
    uint16_t offset = addr_to_offset(addr);

    block_idx_t idx = find_block(STATE_IN_USE, offset);
    if (idx == MAX_BLOCKS) {
        FATAL("No allocation found for 0x%04X", offset);
        return;
    }

    TRACE("Freeing block 0x%04X (%d blocks)", offset, 1 << block_order[idx]);
    block_state[idx] = STATE_FREE;

    while (true) {
        uint16_t buddy_offset = block_offset[idx] ^ (1 << block_order[idx]);
        block_idx_t buddy_idx = find_block(STATE_FREE, buddy_offset);
        if (buddy_idx == MAX_BLOCKS) {
            // No more merging possible
            break;
        }

        // Merge this block with its buddy
        block_state[buddy_idx] = STATE_UNUSED;
        block_offset[idx] &= ~(1 << block_order[idx]);
        block_order[idx]++;
        TRACE("Merged with buddy 0x%04X. Now %d blocks",
              block_offset[buddy_idx], 1 << block_order[idx]);
    }
}

xram_addr_t xram_defrag(xram_addr_t addr) {
    uint16_t offset = addr_to_offset(addr);

    block_idx_t idx = find_block(STATE_IN_USE, offset);
    if (idx == MAX_BLOCKS) {
        FATAL("No allocation found for 0x%04X", offset);
        return 0;
    }

    xram_addr_t new_addr = alloc_blocks_pow2(block_order[idx]);
    if (!new_addr) {
        return addr;
    }

    if (new_addr >= addr) {
        // Not a better address
        xram_free(new_addr);
        return addr;
    }

    xram_memcpy(new_addr, addr, size_from_order(block_order[idx]));
    xram_free(addr);
    return new_addr;
}

void xram_heap_usage(uint16_t* total, uint16_t* free, uint16_t* unused_blocks) {
    *total = HEAP_SIZE;
    *free = 0;
    *unused_blocks = 0;
    for (block_idx_t i = 0; i < MAX_BLOCKS; i++) {
        if (block_state[i] == STATE_FREE) {
            *free += 1 << (block_order[i] + MIN_BLOCK_SIZE_POW2);
        } else if (block_state[i] == STATE_UNUSED) {
            *unused_blocks += 1;
        }
    }
}

void xram_memset(xram_addr_t addr, uint8_t val, uint16_t size) {
    RIA.step0 = 1;
    RIA.addr0 = addr;
    for (; size; size--) {
        RIA.rw0 = val;
    }
}

void xram_memcpy(xram_addr_t dest, xram_addr_t src, uint16_t size) {
    RIA.step0 = 1;
    RIA.step1 = 1;
    RIA.addr0 = dest;
    RIA.addr1 = src;
    for (; size; size--) {
        RIA.rw0 = RIA.rw1;
    }
}

int8_t xram_memcmp(xram_addr_t a, xram_addr_t b, uint16_t size) {
    RIA.step0 = 1;
    RIA.step1 = 1;
    RIA.addr0 = a;
    RIA.addr1 = b;
    while (size) {
        if (RIA.rw0 != RIA.rw1) {
            return 1;
        }
        size--;
    }
    return 0;
}
