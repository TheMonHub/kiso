// Copyright 2026 Podchara Phanthakhot
// SPDX-License-Identifier: Apache-2.0

#ifndef PACK_H
#define PACK_H

#include "kiso/yaml_conf_parser.h"

int PackProject(const char *path, const KisoConfig *project_conf, bool is_verbose);

#endif // PACK_H
