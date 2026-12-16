// Copyright 2026 Podchara Phanthakhot
// SPDX-License-Identifier: Apache-2.0

#include "hook.h"
#include <stddef.h>

#include <lauxlib.h>
#include <lualib.h>

#include "kiso/osal.h"

int RunPackHook(const char *project_dir, const char *pack_hook_path) {
    char cwd[KISO_PATH_MAX];
    if (getcwd(cwd, sizeof(cwd)) == nullptr) {
        return 1;
    }

    if (chdir(project_dir) != 0) {
        return 1;
    }

    lua_State *state = luaL_newstate();
    if (state == NULL) {
        fprintf(stderr, "Failed to create Lua state\n");
        chdir(cwd);
        return 1;
    }

    lua_pushstring(state, project_dir);
    lua_setglobal(state, "projectRootDir");

    if (luaL_dofile(state, pack_hook_path) != LUA_OK) {
        const char *err = lua_tostring(state, -1);
        fprintf(stderr, "Lua error: %s\n", err ? err : "unknown error");
        lua_pop(state, 1);
        lua_close(state);
        chdir(cwd);
        return 1;
    }
    lua_close(state);
    chdir(cwd);
    return 0;
}
