// Copyright 2026 Podchara Phanthakhot
// SPDX-License-Identifier: Apache-2.0

#include "kiso/app.h"

#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <signal.h>
#include <tgmath.h>

#include "kiso/kaf.h"
#include "kiso/kiso_magic.h"
#include "kiso/osal.h"
#include "kiso/verify.h"

#if defined(_WIN32)
#include <tinycthread.h>
#else
#include <threads.h>
#endif

#include <lauxlib.h>
#include <lualib.h>
#include "kiso/time.h"

#include "kiso/version.h"

// I hate Lua stack and I probably messed something up
// BUT if it works, don't touch it.

static void HandleLuaError(lua_State *state);

static int g_argc = 0;
static char **g_argv = nullptr;

static mz_zip_archive *g_kaf = nullptr;

static bool g_should_exit = false;
static int g_exit_code = 0;

static lua_Integer g_limit_callbacks_rate = 0;

static volatile sig_atomic_t g_signal_to_handle = 0;

static void HandleSigIntTerm(int signum) {
    g_signal_to_handle = signum;
}

static int LuaKisoGetVersion(lua_State *state) {
    lua_newtable(state);

    lua_pushinteger(state, kProjectVersionMajor);
    lua_setfield(state, -2, "major");

    lua_pushinteger(state, kProjectVersionMinor);
    lua_setfield(state, -2, "minor");

    lua_pushinteger(state, kProjectVersionPatch);
    lua_setfield(state, -2, "patch");

    lua_pushstring(state, PROJECT_GIT_COMMIT_HASH_LONG);
    lua_setfield(state, -2, "gitCommitHash");

    lua_pushstring(state, PROJECT_GIT_BRANCH);
    lua_setfield(state, -2, "gitBranch");

    return 1;
}

static int LuaKisoGetArgs(lua_State *state) {
    lua_newtable(state);

    for (int i = 0; i < g_argc; i++) {
        lua_pushstring(state, g_argv[i]);
        lua_rawseti(state, -2, i + 1);
    }

    return 1;
}

static int LuaKisoSleep(lua_State *state) {
    const double seconds = luaL_checknumber(state, 1);
    if (!isfinite(seconds) || seconds < 0) {
        return luaL_error(state, "sleep expects a finite non-negative number");
    }
    const double whole = floor(seconds);
    if (whole > (double)LLONG_MAX) {
        return luaL_error(state, "sleep duration is too large");
    }
    const struct timespec ts = {
        .tv_sec = (time_t)whole,
        .tv_nsec = (long)((seconds - whole) * 1e9)
    };
    (void)thrd_sleep(&ts, NULL);
    return 0;
}

static int LuaKisoGetMonotonicTime(lua_State *state) {
    lua_pushnumber(state, GetMonotonicTime());
    return 1;
}

static int LuaKisoSetLimitCallbacksRate(lua_State *state) {
    g_limit_callbacks_rate = luaL_checkinteger(state, 1);
    return 0;
}

static int LuaKisoGetLimitCallbacksRate(lua_State *state) {
    lua_pushinteger(state, g_limit_callbacks_rate);
    return 1;
}

static int LuaKisoExit(lua_State *state) {
    const long long exit_code = luaL_checkinteger(state, 1);

    if (exit_code < INT_MIN || exit_code > INT_MAX) {
        return luaL_error(state, "Exit code must not be outside the range of %d to %d", INT_MIN, INT_MAX);
    }

    const int base_top = lua_gettop(state);

    lua_getglobal(state, "kiso");
    if (!lua_istable(state, -1)) {
        lua_settop(state, base_top);
        g_exit_code = (int)exit_code;
        g_should_exit = true;
        return 0;
    }
    lua_getfield(state, -1, "callbacks");
    if (!lua_istable(state, -1)) {
        lua_settop(state, base_top);
        g_exit_code = (int)exit_code;
        g_should_exit = true;
        return 0;
    }

    lua_getfield(state, -1, "onExit");
    if (!lua_istable(state, -1)) {
        lua_settop(state, base_top);
        g_exit_code = (int)exit_code;
        g_should_exit = true;
        return 0;
    }

    const size_t count = lua_objlen(state, -1);

    for (size_t i = count; i > 0; i--) {
        const int loop_top = lua_gettop(state);
        // NOLINTNEXTLINE(bugprone-narrowing-conversions)
        lua_rawgeti(state, -1, (lua_Integer)i);

        if (lua_isfunction(state, -1)) {
            lua_pushinteger(state, exit_code);

            if (lua_pcall(state, 1, 0, 0) != LUA_OK) {
                HandleLuaError(state);
                lua_settop(state, base_top);
                return 0;
            }
        } else {
            lua_settop(state, loop_top);
        }
    }
    lua_settop(state, base_top);
    g_exit_code = (int)exit_code;
    g_should_exit = true;
    return 0;
}

static int LuaKisoAbort(lua_State *state) {
    const long long exit_code = luaL_checkinteger(state, 1);
    if (!(exit_code >= INT_MIN && exit_code <= INT_MAX)) {
        luaL_error(state, "Exit code must not be outside the range of %d to %d", INT_MIN, INT_MAX);
    }
    g_exit_code = (int)exit_code;
    g_should_exit = true;
    return 0;
}

static int LuaKisoKill(lua_State *state) {
    const long long exit_code = luaL_checkinteger(state, 1);
    if (!(exit_code >= INT_MIN && exit_code <= INT_MAX)) {
        luaL_error(state, "Exit code must not be outside the range of %d to %d", INT_MIN, INT_MAX);
    }
    _Exit((int)exit_code);
}

static int LuaKisoReadKaf(lua_State *state) {
    const char *path = luaL_checkstring(state, 1);
    size_t filesize = 0;
    void *kaf_file = mz_zip_reader_extract_file_to_heap(g_kaf, path, &filesize, 0);
    if (kaf_file == nullptr) {
        lua_pushnil(state);
        return 1;
    }
    lua_pushlstring(state, kaf_file, filesize);
    mz_free(kaf_file);
    return 1;
}

static int LuaKisoKafExists(lua_State *state) {
    const char *path = luaL_checkstring(state, 1);
    const int index = mz_zip_reader_locate_file(g_kaf, path, nullptr, 0);
    lua_pushboolean(state, index >= 0);
    return 1;
}

static int LuaKisoGetLibRealPath(lua_State *state) {
    const char *path = luaL_checkstring(state, 1);

    size_t filesize = 0;
    void *kaf_file = mz_zip_reader_extract_file_to_heap(
        g_kaf,
        path,
        &filesize,
        0
    );

    if (kaf_file == nullptr) {
        lua_pushnil(state);
        return 1;
    }

    // Cleaned up by Cleanup function so no need.
    char real_path[PATH_MAX];
    FILE *fp = CreateTempSharedLib(real_path, sizeof(real_path));

    if (fp == nullptr) {
        mz_free(kaf_file);
        lua_pushnil(state);
        return 1;
    }

    const size_t written = fwrite(kaf_file, 1, filesize, fp);

    mz_free(kaf_file);

    if (written != filesize || fflush(fp) != 0) {
        lua_pushnil(state);
        return 1;
    }

    lua_pushstring(state, real_path);
    return 1;
}

static int LuaKisoGetCurrentWorkingDirectory(lua_State *state) {
    char cwd[KISO_PATH_MAX];
    if (getcwd(cwd, sizeof(cwd)) != nullptr) {
        lua_pushstring(state, cwd);
        return 1;
    }
    return 0;
}

static int LuaKisoSetCurrentWorkingDirectory(lua_State *state) {
    const char *path = luaL_checkstring(state, 1);

    if (chdir(path) == 0) {
        lua_pushstring(state, path);
        return 1;
    }

    return 0;
}


static void HandleLuaError(lua_State *state) {
    const int base_top = lua_gettop(state);

    const char *error_message = lua_tostring(state, -1);
    if (error_message == nullptr) {
        error_message = "Unknown Lua error";
    }

    lua_getglobal(state, "kiso");

    if (!lua_istable(state, -1)) {
        goto error;
    }

    lua_getfield(state, -1, "callbacks");

    if (!lua_istable(state, -1)) {
        goto error;
    }

    lua_getfield(state, -1, "onError");

    if (!lua_isfunction(state, -1)) {
        goto error;
    }

    lua_pushstring(state, error_message);

    if (lua_pcall(state, 1, 0, 0) != LUA_OK) {
        goto error;
    }

    lua_settop(state, base_top);
    return;

    error:
    lua_settop(state, base_top);
    g_exit_code = -1;
    g_should_exit = true;
}

static void HandlePossibleExitRequest(lua_State *state) {
    if (!g_signal_to_handle) {
        return;
    }
    const sig_atomic_t signum = g_signal_to_handle;
    g_signal_to_handle = 0;

    lua_getglobal(state, "kiso");
    if (!lua_istable(state, -1)) {
        lua_pop(state, 1);
        g_exit_code = 128 + signum;
        g_should_exit = true;
        return;
    }

    lua_getfield(state, -1, "callbacks");

    if (!lua_istable(state, -1)) {
        lua_pop(state, 2);
        g_exit_code = 128 + signum;
        g_should_exit = true;
        return;
    }

    lua_getfield(state, -1, "onExitRequest");

    if (!lua_isfunction(state, -1)) {
        lua_pop(state, 3);
        g_exit_code = 128 + signum;
        g_should_exit = true;
        return;
    }

    lua_pushinteger(state, signum);

    if (lua_pcall(state, 1, 0, 0) != LUA_OK) {
        lua_pop(state, 1);
        g_exit_code = 128 + signum;
        g_should_exit = true;
        return;
    }

    lua_pop(state, 3);
}

static void RunUpdate(lua_State* state, double deltaTime, const char *callbackName) {
    const int base_top = lua_gettop(state);

    lua_getglobal(state, "kiso");
    if (!lua_istable(state, -1)) {
        lua_settop(state, base_top);
        return;
    }
    lua_getfield(state, -1, "callbacks");
    if (!lua_istable(state, -1)) {
        lua_settop(state, base_top);
        return;
    }

    lua_getfield(state, -1, callbackName);
    if (!lua_istable(state, -1)) {
        lua_settop(state, base_top);
        return;
    }

    const int callbacks_idx = lua_gettop(state);

    lua_pushnil(state);
    while (lua_next(state, callbacks_idx) != 0) {
        if (lua_isfunction(state, -1)) {
            lua_pushvalue(state, -2);
            lua_insert(state, -2);

            lua_pushnumber(state, deltaTime);
            if (lua_pcall(state, 1, 0, 0) != LUA_OK) {
                HandleLuaError(state);
                lua_settop(state, callbacks_idx + 2);
            }
        }
        lua_pop(state, 1);
    }
    lua_settop(state, base_top);
}

static int SetupAppEnvironment(lua_State *state) {
    luaL_openlibs(state);

    lua_newtable(state);

    lua_pushcfunction(state, LuaKisoGetVersion);
    lua_setfield(state, -2, "getVersion");

    lua_pushcfunction(state, LuaKisoGetArgs);
    lua_setfield(state, -2, "getArgs");

    lua_pushcfunction(state, LuaKisoSleep);
    lua_setfield(state, -2, "sleep");

    lua_pushcfunction(state, LuaKisoGetMonotonicTime);
    lua_setfield(state, -2, "getMonotonicTime");

    lua_pushcfunction(state, LuaKisoSetLimitCallbacksRate);
    lua_setfield(state, -2, "setLimitCallbacksRate");

    lua_pushcfunction(state, LuaKisoGetLimitCallbacksRate);
    lua_setfield(state, -2, "getLimitCallbacksRate");

    lua_pushcfunction(state, LuaKisoReadKaf);
    lua_setfield(state, -2, "readKaf");

    lua_pushcfunction(state, LuaKisoKafExists);
    lua_setfield(state, -2, "kafExists");

    lua_pushcfunction(state, LuaKisoExit);
    lua_setfield(state, -2, "exit");

    lua_pushcfunction(state, LuaKisoAbort);
    lua_setfield(state, -2, "abort");

    lua_pushcfunction(state, LuaKisoKill);
    lua_setfield(state, -2, "kill");

    lua_pushcfunction(state, LuaKisoGetLibRealPath);
    lua_setfield(state, -2, "getLibRealPath");

    lua_pushcfunction(state, LuaKisoGetCurrentWorkingDirectory);
    lua_setfield(state, -2, "getCurrentWorkingDirectory");

    lua_pushcfunction(state, LuaKisoSetCurrentWorkingDirectory);
    lua_setfield(state, -2, "setCurrentWorkingDirectory");

    lua_setglobal(state, "kiso");

    static char bootLua[] = {
#embed "boot.luac"
    };

    if (luaL_loadbufferx(state, bootLua, sizeof(bootLua), "=kiso_boot", "b")) {
        fprintf(stderr, "error: Failed to load built in boot script");
        return -1;
    }

    if (lua_pcall(state, 0, 0, 0) != LUA_OK) {
        fprintf(stderr, "error: Failed to execute built in boot script: %s", lua_tostring(state, -1));
        return -1;
    }
    return 0;
}

int RunApplication(mz_zip_archive *kaf, const int argc, char *argv[]) {
    g_argc = argc;
    g_argv = argv;
    g_kaf = kaf;

    size_t manifest_size = 0;
    void *manifest_data = mz_zip_reader_extract_file_to_heap(kaf, "manifest", &manifest_size, 0);
    if (manifest_data == nullptr) {
        return -2;
    }
    if (manifest_size != sizeof(KisoManifest)) {
        mz_free(manifest_data);
        return -3;
    }

    const auto manifest = (KisoManifest*) manifest_data;

    if (memcmp(manifest->indent.magic, kiso_magic, 5) != 0) {
        mz_free(manifest_data);
        return -4;
    }
    if (manifest->indent.version != kKisoVersion1) {
        mz_free(manifest_data);
        return -4;
    }

    if (VerifyEntryPoint(manifest->entry_point) == false) {
        mz_free(manifest_data);
        return -4;
    }

    char *entry_point = strdup(manifest->entry_point);

    if (manifest->is_bytecode == true && strncmp(manifest->luajit_timestamp, LUAJIT_TIMESTAMP, sizeof(LUAJIT_TIMESTAMP)) != 0) {
        mz_free(manifest_data);
        free(entry_point);
        return -5;
    }
    mz_free(manifest_data);

    char entry_name[sizeof("@code/") + KISO_ENTRY_SIZE] = {};
    snprintf(entry_name, sizeof(entry_name), "@code/%s", entry_point);
    free(entry_point);

    const char *entry_path = entry_name + 1;

    size_t entry_size = 0;
    void *entry_data = mz_zip_reader_extract_file_to_heap(kaf, entry_path, &entry_size, 0);
    if (entry_data == nullptr) {
        return -6;
    }

    lua_State *state = luaL_newstate();

    if (!state) {
        fprintf(stderr, "error: Failed to create Lua state");
        mz_free(entry_data);
        return 1;
    }

    if (SetupAppEnvironment(state) != 0) {
        mz_free(entry_data);
        lua_close(state);
        return -8;
    }

    if (luaL_loadbuffer(state, entry_data, entry_size, entry_name) != 0) {
        fprintf(stderr, "error: Failed to load built in entry point: %s", lua_tostring(state, -1));
        lua_pop(state, 1);
        lua_close(state);
        return -7;
    }
    mz_free(entry_data);

    if (lua_pcall(state, 0, 0, 0) != LUA_OK) {
        HandleLuaError(state);
        lua_close(state);
        CleanupTempSharedLibs();
        return g_exit_code;
    }

    signal(SIGINT, HandleSigIntTerm);
    signal(SIGTERM, HandleSigIntTerm);

    double previous_time = GetMonotonicTime();

    while (!g_should_exit) {
        HandlePossibleExitRequest(state);
        if (g_should_exit) {
            break;
        }

        const double current_time = GetMonotonicTime();
        const double deltaTime = current_time - previous_time;
        const double limit_update_rate = (double)g_limit_callbacks_rate;

        if (limit_update_rate <= 0 || deltaTime >= 1.0 / limit_update_rate) {
            previous_time = current_time;
            RunUpdate(state, deltaTime, "preUpdate");
            if (g_should_exit) {
                 break;
            }
            RunUpdate(state, deltaTime, "update");
            if (g_should_exit) {
                 break;
            }
            RunUpdate(state, deltaTime, "postUpdate");
            if (g_should_exit) {
                 break;
            }
            continue;
        }

        const double remaining_time = 1.0 / limit_update_rate - deltaTime;

        struct timespec ts = {
            .tv_sec = 0,
            .tv_nsec = (long)(remaining_time * 1'000'000'000)
        };

        (void)thrd_sleep(&ts, NULL);
    }

    lua_close(state);
    CleanupTempSharedLibs();
    return g_exit_code;
}
