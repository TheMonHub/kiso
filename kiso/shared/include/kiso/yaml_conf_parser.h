// Copyright 2026 Podchara Phanthakhot
// SPDX-License-Identifier: Apache-2.0

#ifndef YAML_CONF_PARSER_H
#define YAML_CONF_PARSER_H

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <yaml.h>

#include "../../../cli/src/verify.h"

typedef struct {
    char *module;
    char *version;
    char *repository;
} KisoDep;

typedef struct {
    char *name;
    char *entry_point;
    KisoDep *deps;
    size_t dep_count;
} KisoConfig;

static void FreeConfig(KisoConfig *cfg) {
    if (!cfg) return;
    free(cfg->name);
    free(cfg->entry_point);
    for (size_t i = 0; i < cfg->dep_count; i++) {
        free(cfg->deps[i].module);
        free(cfg->deps[i].version);
        free(cfg->deps[i].repository);
    }
    free(cfg->deps);
    *cfg = (KisoConfig){0};
}

static bool ParseDep(yaml_document_t *doc, const yaml_node_t *dep_node, KisoDep *out_dep) {
    if (dep_node->type != YAML_MAPPING_NODE) {
        fprintf(stderr, "error: Dependency '%s' must be an object.\n", out_dep->module);
        return false;
    }

    for (const yaml_node_pair_t *pair = dep_node->data.mapping.pairs.start;
         pair < dep_node->data.mapping.pairs.top; pair++) {
        const yaml_node_t *k = yaml_document_get_node(doc, pair->key);
        const yaml_node_t *v = yaml_document_get_node(doc, pair->value);

        if (!k || k->type != YAML_SCALAR_NODE || !v || v->type != YAML_SCALAR_NODE) {
            fprintf(stderr, "error: Invalid key/value type in dependency '%s'.\n", out_dep->module);
            return false;
        }

        const auto key_str = (const char *)k->data.scalar.value;
        const auto val_str = (const char *)v->data.scalar.value;

        if (strcmp(key_str, "version") == 0) {
            free(out_dep->version);
            out_dep->version = strdup(val_str);
        } else if (strcmp(key_str, "repository") == 0) {
            free(out_dep->repository);
            out_dep->repository = strdup(val_str);
        } else {
            fprintf(stderr, "error: Unknown property '%s' in dependency '%s'.\n",
                    key_str, out_dep->module);
            return false;
        }
    }

    if (!out_dep->version) {
        fprintf(stderr, "error: Dependency '%s' is missing required 'version'.\n", out_dep->module);
        return false;
    }

    return true;
}

static bool ParseDeps(yaml_document_t *doc, const yaml_node_t *deps_node, KisoConfig *cfg) {
    if (deps_node->type == YAML_SCALAR_NODE && deps_node->data.scalar.length == 0) {
        return true;
    }
    if (deps_node->type != YAML_MAPPING_NODE) {
        fprintf(stderr, "error: 'deps' must be a mapping/object.\n");
        return false;
    }

    const size_t count = deps_node->data.mapping.pairs.top - deps_node->data.mapping.pairs.start;
    if (count == 0) {
        return true;
    }

    cfg->deps = calloc(count, sizeof(KisoDep));
    if (!cfg->deps) {
        return false;
    }

    for (const yaml_node_pair_t *pair = deps_node->data.mapping.pairs.start;
         pair < deps_node->data.mapping.pairs.top; pair++) {
        const yaml_node_t *k = yaml_document_get_node(doc, pair->key);
        yaml_node_t *v = yaml_document_get_node(doc, pair->value);

        if (!k || k->type != YAML_SCALAR_NODE) {
            fprintf(stderr, "error: Dependency name must be a string.\n");
            return false;
        }

        KisoDep *current = &cfg->deps[cfg->dep_count++];
        current->module = strdup((const char *)k->data.scalar.value);

        if (!ParseDep(doc, v, current)) {
            return false;
        }
    }

    return true;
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
            free(cfg->entry_point);
            cfg->entry_point = strdup((const char *)v->data.scalar.value);
        } else if (strcmp(key_str, "deps") == 0) {
            if (!ParseDeps(&doc, v, cfg)) {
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