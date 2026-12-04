// Copyright 2026 Podchara Phanthakhot
// SPDX-License-Identifier: Apache-2.0

#include "kiso/common.h"
#include <stdio.h>
#include <stdlib.h>

char *GetAbsolutePath(const char *path) {
    char *absolute_path = realpath(path, NULL);

    if (absolute_path == NULL) {
        perror("realpath");
        return NULL;
    }

    return absolute_path;
}
