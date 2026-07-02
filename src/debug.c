/*
 * SPDX-License-Identifier: MIT
 */

#include "debug.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

void log_message(char const* level, char const* file, int line, char const* msg,
                 ...) {
    va_list args;
    va_start(args, msg);
    char const* fn = strrchr(file, '/');
    if (!fn) {
        fn = file;
    } else {
        fn++;
    }
    printf("%s:%d %s - ", fn, line, level);
    vprintf(msg, args);
    printf("\n");
    va_end(args);
}
