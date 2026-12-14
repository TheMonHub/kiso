// Copyright 2026 Podchara Phanthakhot
// SPDX-License-Identifier: Apache-2.0

#ifndef KAF_H
#define KAF_H

#include "kiso/yaml_conf_parser.h"

#include <stdint.h>
#include <string.h>

#define KISO_MAGIC { '\x7f', 'K', 'I', 'S', 'O' }
#define KISO_ENTRY_SIZE (16 + 1)

enum KisoVersion : uint32_t {
    kKisoVersion1 = 1,
};

typedef struct KisoIndent {
    char magic[5];
    uint32_t version;
} KisoIndent;

typedef struct KisoManifest {
    KisoIndent indent;
    char luajit_timestamp[sizeof(LUAJIT_TIMESTAMP)];
    char entry_point[KISO_ENTRY_SIZE];
    bool is_bytecode;
} KisoManifest;

int PackProject(const char *path, const char *out_path, const KisoConfig *project_conf, bool is_verbose);
int PackProjectToBuffer(const char *path, char **buffer_out, size_t *buffer_size, const KisoConfig *project_conf, bool is_verbose);

static bool HasKisoExtension(const char *path) {
    const char *ext = strrchr(path, '.');
    return ext != nullptr && strcmp(ext, ".kiso") == 0;
}

#endif // KAF_H
