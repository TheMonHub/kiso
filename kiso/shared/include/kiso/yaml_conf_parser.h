// Copyright 2026 Podchara Phanthakhot
// SPDX-License-Identifier: Apache-2.0

#ifndef YAML_CONF_PARSER_H
#define YAML_CONF_PARSER_H

#include <stdio.h>

typedef struct {
    char *name;
    char *entry_point;
    bool is_bytecode;
} KisoConfig;

void FreeConfig(KisoConfig *cfg);

bool parse_yaml_config(FILE *yaml, KisoConfig *cfg);

#endif // YAML_CONF_PARSER_H