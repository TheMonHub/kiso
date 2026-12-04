// Copyright 2026 Podchara Phanthakhot
// SPDX-License-Identifier: Apache-2.0

#ifndef COMMON_H
#define COMMON_H

#include <ctype.h>

#define ARRAY_SIZE(x) (sizeof(x) / sizeof((x)[0]))

#define TO_STR(x) #x
#define TO_STR_EXPAND(x) TO_STR(x)

#define LINE_SEPARATOR "==========================="

constexpr int kMaxFramesInFlight = 2;


static int kiso_strcasecmp(const char *s1, const char *s2) {
    while (*s1 && *s2) {
        const int diff = tolower((unsigned char)*s1) - tolower((unsigned char)*s2);
        if (diff != 0) {
            return diff;
        }
        s1++;
        s2++;
    }
    return tolower((unsigned char)*s1) - tolower((unsigned char)*s2);
}

char *GetAbsolutePath(const char *path);

#endif // COMMON_H
