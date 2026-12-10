// Copyright 2026 Podchara Phanthakhot
// SPDX-License-Identifier: Apache-2.0

#ifndef KAF_H
#define KAF_H

#include "kiso/yaml_conf_parser.h"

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

int PackProject(const char *path, const char *out_path, const KisoConfig *project_conf, bool is_verbose);
int PackProjectToBuffer(const char *path, char **buffer_out, size_t *buffer_size, const KisoConfig *project_conf, bool is_verbose);
int UnpackProject(const char *archive_path, const char *out_path);

#endif // KAF_H
