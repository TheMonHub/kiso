// Copyright 2026 Podchara Phanthakhot
// SPDX-License-Identifier: Apache-2.0

#ifndef UPDATE_CMD_CALLBACK_H
#define UPDATE_CMD_CALLBACK_H

#include <stdio.h>
#include <stdlib.h>

#include <args.h>

#include "kiso/common.h"
#include "kiso/osal.h"
#include "kiso/verify.h"

static bool KisoUpdateDirectory(const char *path, bool dry_run, bool verbose) {
    if (GetPathType(path) == kPathDirectory) {
        return true;
    }

    if (dry_run) {
        printf("[DRY RUN] Create directory: %s\n", path);
        return true;
    }

    if (!CREATE_DIR(path)) {
        perror(path);
        return false;
    }

    if (verbose) {
        printf("[VERBOSE] Created directory: %s\n", path);
    }

    return true;
}

static bool KisoUpdateFile(const char *path, const char *data, size_t size, bool dry_run, bool verbose) {
    if (dry_run) {
        printf("[DRY RUN] Update file: %s\n", path);
        return true;
    }

    FILE *file = fopen(path, "wb");

    if (file == nullptr) {
        perror(path);
        return false;
    }

    bool success = true;

    if (data != nullptr && size != 0) {
        success = fwrite(data, 1, size, file) == size;
    }

    if (fclose(file) == EOF) {
        success = false;
    }

    if (!success) {
        perror(path);
        return false;
    }

    if (verbose) {
        printf("[VERBOSE] Updated file: %s\n", path);
    }

    return true;
}

static int UpdateCmdCallback(char *cmd_name, ArgParser *cmd_parser) {
    const int args_i = ap_count_args(cmd_parser);

    if (args_i > 1) {
        fprintf(stderr, "error: Too many arguments\n");
        return 1;
    }

    if (args_i == 0) {
        fprintf(stderr, "error: Too few arguments\n");
        return 1;
    }

    const bool is_dry_run = ap_found(cmd_parser, "dry-run");
    const bool is_verbose = ap_found(cmd_parser, "verbose");

    char *arg = TrimView(ap_get_arg_at_index(cmd_parser, 0));

    if (!VerifyName(arg)) {
        return 1;
    }

    if (GetPathType(arg) != kPathDirectory) {
        fprintf(stderr, "error: Project directory does not exist\n");
        return 1;
    }

    printf("Update project: %s\n", arg);

    char *temp = JoinPath(arg, ".kiso");

    if (temp == nullptr) {
        return 1;
    }

    if (!KisoUpdateDirectory(temp, is_dry_run, is_verbose)) {
        free(temp);
        return 1;
    }

    free(temp);

    constexpr char kiso_lua_def_dat[] = {
#embed ".kiso/kiso.d.lua"
    };

    temp = JoinPath(arg, ".kiso/kiso.d.lua");

    if (temp == nullptr) {
        return 1;
    }

    if (!KisoUpdateFile(temp, kiso_lua_def_dat, sizeof(kiso_lua_def_dat), is_dry_run, is_verbose)) {
        free(temp);
        return 1;
    }

    free(temp);

    constexpr char kiso_schema_json_dat[] = {
#embed ".kiso/kiso.schema.json"
    };

    temp = JoinPath(arg, ".kiso/kiso.schema.json");

    if (temp == nullptr) {
        return 1;
    }

    if (!KisoUpdateFile(temp, kiso_schema_json_dat, sizeof(kiso_schema_json_dat), is_dry_run, is_verbose)) {
        free(temp);
        return 1;
    }

    free(temp);

    return 0;
}

#endif // UPDATE_CMD_CALLBACK_H