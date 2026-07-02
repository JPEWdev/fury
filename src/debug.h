/*
 * SPDX-License-Identifier: MIT
 */

#ifndef _DEBUG_H
#define _DEBUG_H

#include <stdlib.h>

#define FATAL(...)                                             \
    do {                                                       \
        log_message("FATAL", __FILE__, __LINE__, __VA_ARGS__); \
        exit(1);                                               \
    } while (0);

#define ERROR(...) log_message("ERROR", __FILE__, __LINE__, __VA_ARGS__);

#if DEBUG_LEVEL > 1
#define WARN(...) log_message("WARN", __FILE__, __LINE__, __VA_ARGS__)
#else
#define WARN(...)
#endif

#if DEBUG_LEVEL > 2
#define INFO(...) log_message("INFO", __FILE__, __LINE__, __VA_ARGS__)
#else
#define INFO(...)
#endif

#if DEBUG_LEVEL > 3
#define DEBUG(...) log_message("DEBUG", __FILE__, __LINE__, __VA_ARGS__)
#else
#define DEBUG(...)
#endif

#if DEBUG_LEVEL > 4
#define TRACE(...) log_message("TRACE", __FILE__, __LINE__, __VA_ARGS__)
#else
#define TRACE(...)
#endif

void log_message(char const* level, char const* file, int line, char const* msg,
                 ...);

#endif
