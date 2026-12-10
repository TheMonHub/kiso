// Copyright 2026 Podchara Phanthakhot
// SPDX-License-Identifier: Apache-2.0

#ifndef NEW_CMD_CALLBACK_H
#define NEW_CMD_CALLBACK_H

#include <stdio.h>

#include <args.h>
#include <stdlib.h>
#include <string.h>

#include "kiso/verify.h"

#if defined(_WIN32)
#include <direct.h>
#include <windows.h>

#define CREATE_DIR(path) _mkdir(path)

static bool DirectoryExists(const char *path) {
    const DWORD attrs = GetFileAttributesA(path);
    return attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY) != 0;
}
#else
#include <sys/stat.h>
#define CREATE_DIR(path) mkdir(path, 0755)

static bool DirectoryExists(const char *path) {
    struct stat st;
    return (stat(path, &st) == 0) && S_ISDIR(st.st_mode);
}
#endif


static bool KisoCreateDirectory(const char *path, bool dry_run, bool verbose) {
    if (dry_run) {
        printf("[DRY RUN] Create directory: %s\n", path);
        return true;
    }

    if (CREATE_DIR(path)) {
        perror(path);
        return false;
    }

    if (verbose) {
        printf("[VERBOSE] Created directory: %s\n", path);
    }

    return true;
}

static bool KisoCreateFile(const char *path, const char *data, size_t size, bool dry_run, bool verbose) {
    if (dry_run) {
        printf("[DRY RUN] Create file: %s\n", path);
        return true;
    }

    FILE *file = fopen(path, "wb");

    if (file == NULL) {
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
        printf("[VERBOSE] Created file: %s\n", path);
    }

    return true;
}

static bool CreateFileFprintf(const char *path, const char *format, const char* string, bool dry_run, bool verbose) {
    if (dry_run) {
        printf("[DRY RUN] Create file: %s\n", path);
        return true;
    }

    FILE *file = fopen(path, "wb");

    if (file == NULL) {
        perror(path);
        return false;
    }

    bool success = fprintf(file, format, string) >= 0;

    if (fclose(file) == EOF) {
        success = false;
    }

    if (!success) {
        perror(path);
        return false;
    }

    if (verbose) {
        printf("[VERBOSE] Created file: %s\n", path);
    }

    return true;
}

static int NewCmdCallback(char* cmd_name, ArgParser* cmd_parser) {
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
    const bool valid = VerifyName(arg);
    if (!valid) {
        return 1;
    }

    if (DirectoryExists(arg)) {
        fprintf(stderr, "error: Directory already exists\n");
        return 1;
    }

    printf("New project: %s\n", arg);

    if (!KisoCreateDirectory(arg, is_dry_run, is_verbose)) {
        return 1;
    }

    // The longest path is /.kiso/kiso.schema.json
    const size_t temp_size = strlen(arg) + sizeof("/.kiso/kiso.schema.json");
    char *temp = malloc(temp_size);

    snprintf(temp, temp_size, "%s/.kiso", arg);
    if (!KisoCreateDirectory(temp, is_dry_run, is_verbose)) {
        return 1;
    }

    snprintf(temp, temp_size, "%s/src", arg);
    if (!KisoCreateDirectory(temp, is_dry_run, is_verbose)) {
        return 1;
    }

    snprintf(temp, temp_size, "%s/shaders", arg);
    if (!KisoCreateDirectory(temp, is_dry_run, is_verbose)) {
        return 1;
    }

    snprintf(temp, temp_size, "%s/output", arg);
    if (!KisoCreateDirectory(temp, is_dry_run, is_verbose)) {
        return 1;
    }

    snprintf(temp, temp_size, "%s/assets", arg);
    if (!KisoCreateDirectory(temp, is_dry_run, is_verbose)) {
        return 1;
    }

    snprintf(temp, temp_size, "%s/extern", arg);
    if (!KisoCreateDirectory(temp, is_dry_run, is_verbose)) {
        return 1;
    }

    snprintf(temp, temp_size, "%s/.kiso/kiso.d.lua", arg);
    constexpr char kiso_lua_def_dat[] = {
#embed ".kiso/kiso.d.lua"
    };
    if (!KisoCreateFile(temp, kiso_lua_def_dat, sizeof(kiso_lua_def_dat), is_dry_run, is_verbose)) {
        return 1;
    }

    snprintf(temp, temp_size, "%s/.luarc.json", arg);
    constexpr char luarc_json_dat[] = {
#embed ".luarc.json"
    };
    if (!KisoCreateFile(temp, luarc_json_dat, sizeof(luarc_json_dat), is_dry_run, is_verbose)) {
        return 1;
    }

    snprintf(temp, temp_size, "%s/src/main.lua", arg);
    constexpr char main_dat[] = {
#embed "example_main.lua"
    };
    if (!KisoCreateFile(temp, main_dat, sizeof(main_dat), is_dry_run, is_verbose)) {
        return 1;
    }

    snprintf(temp, temp_size, "%s/.kiso/kiso.schema.json", arg);
    constexpr char kiso_schema_json_dat[] = {
#embed ".kiso/kiso.schema.json"
    };
    if (!KisoCreateFile(temp, kiso_schema_json_dat, sizeof(kiso_schema_json_dat), is_dry_run, is_verbose)) {
        return 1;
    }

    snprintf(temp, temp_size, "%s/kiso.yaml", arg);
    constexpr char kiso_yaml_dat[] = {
#embed "kiso.yaml"
        , '\0'
    };
    if (!CreateFileFprintf(temp, kiso_yaml_dat, arg, is_dry_run, is_verbose)) {
        return 1;
    }

    return 0;
}

#endif // NEW_CMD_CALLBACK_H
