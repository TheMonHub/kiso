// Copyright 2026 Podchara Phanthakhot
// SPDX-License-Identifier: Apache-2.0

#include "hook.h"
#include <stddef.h>

#include <lauxlib.h>
#include <lualib.h>

int RunPackHook(const char *project_dir, const char *pack_hook_path) {
    lua_State *state = luaL_newstate();
    if (state == NULL) {
        fprintf(stderr, "Failed to create Lua state\n");
        return 1;
    }

    lua_pushstring(state, project_dir);
    lua_setglobal(state, "projectRootDir");

    if (luaL_dofile(state, pack_hook_path) != LUA_OK) {
        const char *err = lua_tostring(state, -1);
        fprintf(stderr, "Lua error: %s\n", err ? err : "unknown error");
        lua_pop(state, 1);
        lua_close(state);
        return 1;
    }
    lua_close(state);
    return 0;
}
