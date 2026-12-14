// Copyright 2026 Podchara Phanthakhot
// SPDX-License-Identifier: Apache-2.0

#ifndef PACK_CMD_CALLBACK_H
#define PACK_CMD_CALLBACK_H

#include <args.h>
#include "kiso/kaf.h"

#define LOG_VERBOSE(verbose, fmt, ...) \
    if (verbose) { \
        printf("[VERBOSE] " fmt "\n", ##__VA_ARGS__); \
    } \
    (void)0

static int PackCmdCallback(char *cmd_name, ArgParser *cmd_parser) {
    const int args_i = ap_count_args(cmd_parser);

    if (args_i > 1) {
        fprintf(stderr, "error: Too many arguments\n");
        return 1;
    }

    const bool is_verbose = ap_found(cmd_parser, "verbose");

    const char *output = ap_get_str_value(cmd_parser, "output");
    const size_t output_len = strlen(output);

    const char *path = ".";

    if (args_i > 0) {
        path = ap_get_arg_at_index(cmd_parser, 0);
    }

    const size_t config_str_size = strlen(path) + sizeof("/kiso.yaml");
    char *config_path = malloc(config_str_size);

    if (config_path == nullptr) {
        fprintf(stderr, "error: Failed to allocate memory for config path\n");
        return 1;
    }

    snprintf(config_path, config_str_size, "%s/kiso.yaml", path);

    LOG_VERBOSE(is_verbose, "Opening project config at '%s'", config_path);

    FILE *project_conf_file = fopen(config_path, "r");
    free(config_path);

    if (project_conf_file == nullptr) {
        fprintf(stderr, "error: Failed to open kiso.yaml\n");
        return 1;
    }

    KisoConfig project_conf = {};

    if (!parse_yaml_config(project_conf_file, &project_conf)) {
        fprintf(stderr, "error: Failed to parse kiso.yaml\n");
        fclose(project_conf_file);
        return 1;
    }

    fclose(project_conf_file);

    char *out_path;

    if (output[output_len - 1] == '/' || output[output_len - 1] == '\\') {
        const size_t out_path_size = strlen(output) + strlen(project_conf.name) + sizeof(".kiso");
        out_path = malloc(out_path_size);
        if (out_path == nullptr) {
            fprintf(stderr, "error: Failed to allocate memory for output path\n");
            return 1;
        }
        snprintf(out_path, out_path_size, "%s%s.kiso", out_path, project_conf.name);
    } else {
        out_path = strdup(output);
        if (out_path == nullptr) {
            fprintf(stderr, "error: Failed to allocate memory for output path\n");
            return 1;
        }
    }

    const int result = PackProject(path, out_path, &project_conf, is_verbose);

    free(out_path);

    FreeConfig(&project_conf);
    return result;
}

#undef LOG_VERBOSE

#endif // PACK_CMD_CALLBACK_H