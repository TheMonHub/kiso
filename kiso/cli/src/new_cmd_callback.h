// Copyright 2026 Podchara Phanthakhot
// SPDX-License-Identifier: Apache-2.0

#ifndef NEW_CMD_CALLBACK_H
#define NEW_CMD_CALLBACK_H

#include <stdio.h>

#include <args.h>
#include <stdlib.h>

#include "kiso/common.h"
#include "kiso/osal.h"
#include "kiso/verify.h"

static bool KisoCreateDirectory(const char *path, bool dry_run, bool verbose) {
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

static bool KisoCreateFile(const char *path, const char *data, size_t size, bool dry_run, bool verbose) {
    if (dry_run) {
        printf("[DRY RUN] Create file: %s\n", path);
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

    if (file == nullptr) {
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

    if (GetPathType(arg) != kPathNotFound) {
        fprintf(stderr, "error: Directory already exists\n");
        return 1;
    }

    printf("New project: %s\n", arg);

    if (!KisoCreateDirectory(arg, is_dry_run, is_verbose)) {
        return 1;
    }

    char *temp = JoinPath(arg, ".kiso");
    if (temp == nullptr) {
        return 1;
    }
    if (!KisoCreateDirectory(temp, is_dry_run, is_verbose)) {
        free(temp);
        return 1;
    }
    free(temp);

    temp = JoinPath(arg, "src");
    if (temp == nullptr) {
        return 1;
    }
    if (!KisoCreateDirectory(temp, is_dry_run, is_verbose)) {
        free(temp);
        return 1;
    }
    free(temp);

    temp = JoinPath(arg, "assets");
    if (temp == nullptr) {
        return 1;
    }
    if (!KisoCreateDirectory(temp, is_dry_run, is_verbose)) {
        free(temp);
        return 1;
    }
    free(temp);

    temp = JoinPath(arg, ".luarocks");
    if (temp == nullptr) {
        return 1;
    }
    if (!KisoCreateDirectory(temp, is_dry_run, is_verbose)) {
        free(temp);
        return 1;
    }
    free(temp);

    temp = JoinPath(arg, "lua_modules");
    if (temp == nullptr) {
        return 1;
    }
    if (!KisoCreateDirectory(temp, is_dry_run, is_verbose)) {
        free(temp);
        return 1;
    }
    free(temp);

    temp = JoinPath(arg, "lua_modules/share");
    if (temp == nullptr) {
        return 1;
    }
    if (!KisoCreateDirectory(temp, is_dry_run, is_verbose)) {
        free(temp);
        return 1;
    }
    free(temp);

    temp = JoinPath(arg, "lua_modules/share/lua");
    if (temp == nullptr) {
        return 1;
    }
    if (!KisoCreateDirectory(temp, is_dry_run, is_verbose)) {
        free(temp);
        return 1;
    }
    free(temp);

    temp = JoinPath(arg, "lua_modules/share/lua/5.1");
    if (temp == nullptr) {
        return 1;
    }
    if (!KisoCreateDirectory(temp, is_dry_run, is_verbose)) {
        free(temp);
        return 1;
    }
    free(temp);

    temp = JoinPath(arg, "lua_modules/lib");
    if (temp == nullptr) {
        return 1;
    }
    if (!KisoCreateDirectory(temp, is_dry_run, is_verbose)) {
        free(temp);
        return 1;
    }
    free(temp);

    temp = JoinPath(arg, "lua_modules/lib/lua");
    if (temp == nullptr) {
        return 1;
    }
    if (!KisoCreateDirectory(temp, is_dry_run, is_verbose)) {
        free(temp);
        return 1;
    }
    free(temp);

    temp = JoinPath(arg, "lua_modules/lib/lua/5.1");
    if (temp == nullptr) {
        return 1;
    }
    if (!KisoCreateDirectory(temp, is_dry_run, is_verbose)) {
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
    if (!KisoCreateFile(temp, kiso_lua_def_dat, sizeof(kiso_lua_def_dat), is_dry_run, is_verbose)) {
        free(temp);
        return 1;
    }
    free(temp);

    constexpr char luarc_json_dat[] = {
#embed ".luarc.json"
    };

    temp = JoinPath(arg, ".luarc.json");
    if (temp == nullptr) {
        return 1;
    }
    if (!KisoCreateFile(temp, luarc_json_dat, sizeof(luarc_json_dat), is_dry_run, is_verbose)) {
        free(temp);
        return 1;
    }
    free(temp);

    constexpr char main_dat[] = {
#embed "example_main.lua"
    };

    temp = JoinPath(arg, "src/main.lua");
    if (temp == nullptr) {
        return 1;
    }
    if (!KisoCreateFile(temp, main_dat, sizeof(main_dat), is_dry_run, is_verbose)) {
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
    };
    if (!KisoCreateFile(temp, kiso_schema_json_dat, sizeof(kiso_schema_json_dat), is_dry_run, is_verbose)) {
        free(temp);
        return 1;
    }
    free(temp);

    constexpr char luarocks_default_lua_ver_dat[] = {
#embed ".luarocks/default-lua-version.lua"
    };

    temp = JoinPath(arg, ".luarocks/default-lua-version.lua");
    if (temp == nullptr) {
        return 1;
    }
    if (!KisoCreateFile(temp, luarocks_default_lua_ver_dat, sizeof(luarocks_default_lua_ver_dat), is_dry_run, is_verbose)) {
        free(temp);
        return 1;
    }
    free(temp);

    constexpr char luarocks_conf_dat[] = {
#embed ".luarocks/config-5.1.lua"
    };

    temp = JoinPath(arg, ".luarocks/config-5.1.lua");
    if (temp == nullptr) {
        return 1;
    }
    if (!KisoCreateFile(temp, luarocks_conf_dat, sizeof(luarocks_conf_dat), is_dry_run, is_verbose)) {
        free(temp);
        return 1;
    }
    free(temp);

    constexpr char kiso_yaml_dat[] = {
#embed "kiso.yaml"
        , '\0'
    };

    temp = JoinPath(arg, "kiso.yaml");
    if (temp == nullptr) {
        return 1;
    }
    if (!CreateFileFprintf(temp, kiso_yaml_dat, arg, is_dry_run, is_verbose)) {
        free(temp);
        return 1;
    }
    free(temp);

    constexpr char hook_lua_dat[] = {
#embed "hook.lua"
    };

    temp = JoinPath(arg, "hook.lua");
    if (temp == nullptr) {
        return 1;
    }
    if (!KisoCreateFile(temp, hook_lua_dat, sizeof(hook_lua_dat), is_dry_run, is_verbose)) {
        free(temp);
        return 1;
    }
    free(temp);

    constexpr char git_ignore_dat[] = {
#embed ".gitignore"
    };

    temp = JoinPath(arg, ".gitignore");
    if (temp == nullptr) {
        return 1;
    }
    if (!KisoCreateFile(temp, git_ignore_dat, sizeof(git_ignore_dat), is_dry_run, is_verbose)) {
        free(temp);
        return 1;
    }
    free(temp);

    return 0;
}


#endif // NEW_CMD_CALLBACK_H
