// Copyright 2026 Podchara Phanthakhot
// SPDX-License-Identifier: Apache-2.0

#ifndef PACK_H
#define PACK_H

#include "yaml_conf_parser.h"

int PackProject(const char *path, const char *out_path, const KisoConfig *project_conf, bool is_verbose);
int PackProjectToBuffer(const char *path, char **buffer_out, size_t *buffer_size, const KisoConfig *project_conf, bool is_verbose);

#endif // PACK_H
