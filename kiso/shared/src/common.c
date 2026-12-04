// Copyright 2026 Podchara Phanthakhot
// SPDX-License-Identifier: Apache-2.0

#include "kiso/common.h"
#include <stdio.h>
#include <stdlib.h>

char *GetAbsolutePath(const char *path) {
    char *absolute_path;
#if defined(_WIN32)
    absolute_path = _fullpath(nullptr, path, 0);
#elif defined(__unix__) || defined(__APPLE__)
    absolute_path = realpath(path, nullptr);
#endif

    if (absolute_path == NULL) {
        perror("realpath");
        return NULL;
    }

    return absolute_path;
}
