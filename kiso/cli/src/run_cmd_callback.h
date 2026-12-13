// Copyright 2026 Podchara Phanthakhot
// SPDX-License-Identifier: Apache-2.0

#ifndef RUN_CMD_CALLBACK_H
#define RUN_CMD_CALLBACK_H

#include <args.h>
#include "kiso/app.h"
#include "kiso/kaf.h"

// TODO: Implement .kiso file loading

static int RunCmdCallback(char *cmd_name, ArgParser *cmd_parser) {
    const int args_i = ap_count_args(cmd_parser);

    const char *path = ".";

    if (args_i > 0) {
        path = ap_get_arg_at_index(cmd_parser, 0);
    }

    const KisoPathType path_type = GetPathType(path);

    switch (path_type) {
        case kPathDirectory:
{
            const size_t config_str_size = strlen(path) + sizeof("/kiso.yaml");
            char *config_path = malloc(config_str_size);
            if (config_path == nullptr) {
                fprintf(stderr, "error: Failed to allocate memory for config path\n");
                return 1;
            }
            snprintf(config_path, config_str_size, "%s/kiso.yaml", path);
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

            char *buffer;
            size_t buffer_size;
            const int pack_result = PackProjectToBuffer(path, &buffer, &buffer_size, &project_conf, false);
            if (pack_result != 0) {
                return 1;
            }

            FreeConfig(&project_conf);

            mz_zip_archive kaf = {0};
            if (!mz_zip_reader_init_mem(&kaf, buffer, buffer_size, 0)) {
                fprintf(stderr, "Failed to read KAF: %s\n", mz_zip_get_error_string(mz_zip_get_last_error(&kaf)));
                return -1;
            }
            const int status = RunApplication(&kaf, args_i > 0 ? args_i - 1 : 0, args_i > 0 ? ap_get_args(cmd_parser) + 1 : nullptr);
            mz_zip_reader_end(&kaf);
            return status;
}
        case kPathFile:
{
            mz_zip_archive kaf = {0};
            if (!mz_zip_reader_init_file(&kaf, path, 0)) {
                fprintf(stderr, "error: Failed to read KAF: %s\n", mz_zip_get_error_string(mz_zip_get_last_error(&kaf)));
                return 1;
            }
            const int status = RunApplication(&kaf, args_i > 0 ? args_i - 1 : 0, args_i > 0 ? ap_get_args(cmd_parser) + 1 : nullptr);
            mz_zip_reader_end(&kaf);
            return status;
}
            case kPathNotFound:
            fprintf(stderr, "error: Path '%s' does not exist\n", path);
            return 1;
        case kPathOther:
        default:
            fprintf(stderr, "error: '%s' is not a valid directory or file\n", path);
            return 1;
    }
}

#endif // RUN_CMD_CALLBACK_H
