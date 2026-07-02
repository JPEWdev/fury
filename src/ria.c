/*
 * SPDX-License-Identifier: MIT
 */
#include "ria.h"

#include <rp6502.h>

long ria_attr_get(unsigned char id) {
    ria_set_a(id);
    return ria_call_long(RIA_OP_ATTR_GET);
}

