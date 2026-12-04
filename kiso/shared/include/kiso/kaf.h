// Copyright 2026 Podchara Phanthakhot
// SPDX-License-Identifier: Apache-2.0

#ifndef KAF_H
#define KAF_H

#include <stdint.h>

#define KISO_MAGIC { '\x7f', 'K', 'I', 'S', 'O' }

enum KisoVersion : uint32_t {
    kKisoVersion1 = 1,
};

typedef struct KisoIndent {
    char magic[5];
    uint32_t version;
} KisoIndent;

typedef struct KisoManifest {
    KisoIndent indent;
    char luajit_timestamp[10 + 1];
    char entry_point[16 + 1];
    bool is_bytecode;
} KisoManifest;

#endif // KAF_H
