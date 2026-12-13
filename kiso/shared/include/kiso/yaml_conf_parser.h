// Copyright 2026 Podchara Phanthakhot
// SPDX-License-Identifier: Apache-2.0

#ifndef YAML_CONF_PARSER_H
#define YAML_CONF_PARSER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <yaml.h>

#include "common.h"
#include "verify.h"

typedef struct {
    char *name;
    char *entry_point;
    bool is_bytecode;
} KisoConfig;

static void FreeConfig(KisoConfig *cfg) {
    if (!cfg) return;
    free(cfg->name);
    free(cfg->entry_point);
}

static bool parse_yaml_config(FILE *yaml, KisoConfig *cfg) {
    yaml_parser_t parser;
    yaml_document_t doc;
    bool ok = false;

    if (!yaml_parser_initialize(&parser)) {
        fprintf(stderr, "error: Failed to initialize YAML parser\n");
        return false;
    }

    yaml_parser_set_input_file(&parser, yaml);

    if (!yaml_parser_load(&parser, &doc)) {
        fprintf(stderr, "error: Failed to load YAML document\n");
        yaml_parser_delete(&parser);
        return false;
    }

    yaml_node_t *root_node = yaml_document_get_root_node(&doc);
    if (!root_node || root_node->type != YAML_MAPPING_NODE) {
        fprintf(stderr, "error: YAML root must be a mapping/object\n");
        goto cleanup;
    }

    for (yaml_node_pair_t *pair = root_node->data.mapping.pairs.start;
         pair < root_node->data.mapping.pairs.top; pair++) {
        yaml_node_t *k = yaml_document_get_node(&doc, pair->key);
        yaml_node_t *v = yaml_document_get_node(&doc, pair->value);

        if (!k || k->type != YAML_SCALAR_NODE) {
            fprintf(stderr, "error: Top-level keys must be strings.\n");
            goto cleanup;
        }

        auto key_str = (const char *)k->data.scalar.value;

        if (strcmp(key_str, "name") == 0) {
            if (!v || v->type != YAML_SCALAR_NODE || v->data.scalar.length < 1 || v->data.scalar.length > 64) {
                fprintf(stderr, "error: 'name' must be a string between 1 and 64 chars.\n");
                goto cleanup;
            }
            if (!VerifyName((const char *)v->data.scalar.value)) {
                fprintf(stderr, "error: 'name' must be a valid character.\n");
                goto cleanup;
            }
            free(cfg->name);
            cfg->name = strdup((const char *)v->data.scalar.value);
        } else if (strcmp(key_str, "entry_point") == 0) {
            if (!v || v->type != YAML_SCALAR_NODE || v->data.scalar.length < 1 || v->data.scalar.length > 16) {
                fprintf(stderr, "error: 'entry_point' must be a string between 1 and 16 chars.\n");
                goto cleanup;
            }
            if (!VerifyEntryPoint((const char *)v->data.scalar.value)) {
                fprintf(stderr, "error: 'entry_point' must be a valid character.\n");
                goto cleanup;
            }
            free(cfg->entry_point);
            cfg->entry_point = strdup((const char *)v->data.scalar.value);
        } else if (strcmp(key_str, "compile_bytecode") == 0) {
            if (!v || v->type != YAML_SCALAR_NODE) {
                fprintf(stderr, "error: 'compile_bytecode' must be a boolean.\n");
                goto cleanup;
            }

            auto value = (const char *)v->data.scalar.value;

            if (kiso_strcasecmp(value, "true") == 0) {
                cfg->is_bytecode = true;
            } else if (kiso_strcasecmp(value, "false") == 0) {
                cfg->is_bytecode = false;
            } else {
                fprintf(stderr, "error: 'compile_bytecode' must be true or false.\n");
                goto cleanup;
            }
        }
    }

    if (!cfg->name || !cfg->entry_point) {
        fprintf(stderr, "error: Missing required field ('name' or 'entry_point').\n");
        goto cleanup;
    }

    ok = true;

cleanup:
    if (!ok) {
        FreeConfig(cfg);
    }
    yaml_document_delete(&doc);
    yaml_parser_delete(&parser);
    return ok;
}

#endif // YAML_CONF_PARSER_H