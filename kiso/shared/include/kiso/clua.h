#ifndef CLUA_H
#define CLUA_H

// Copyright 2026 Dechawut Udomsri
// SPDX-License-Identifier: Apache-2.0

#include <stddef.h>

int CompileLuaToBuffer(const char *input_path, char **buffer, size_t *size);

#endif /* ifndef CLUA_H */
