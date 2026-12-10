// Copyright 2026 Dechawut Udomsri
// SPDX-License-Identifier: Apache-2.0

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <lua5.1/lua.h>
#include <lua5.1/lualib.h>
#include <lua5.1/lauxlib.h>

typedef struct LuaBuffer {
    char *data;
    size_t size;
    size_t capacity;
} LuaBuffer;

static int LuaBufferWriter(lua_State *state, const void *data, size_t size, void *user_data) {
    (void)state;
    LuaBuffer *buffer = user_data;
    if (size > SIZE_MAX - buffer->size) {
        return 1;
    }

    const size_t required = buffer->size + size;
        if (required > buffer->capacity) {
        size_t capacity = buffer->capacity == 0 ? 4096 : buffer->capacity;
        while (capacity < required) {
            if (capacity > SIZE_MAX / 2) {
                capacity = required;
                break;
            }
            capacity *= 2;
        }
        char *new_data = realloc(buffer->data, capacity);
        if (new_data == NULL) {
            return 1;
        }
        buffer->data = new_data;
        buffer->capacity = capacity;
    }

    memcpy(buffer->data + buffer->size, data, size);
    buffer->size = required;
    return 0;
}

int CompileLuaToBuffer(const char *input_path, char **buffer, size_t *size) {
    *buffer = NULL;
    *size = 0;
    lua_State *L = luaL_newstate();
    if (!L) {
        fprintf(stderr, "error: Failed to create Lua state.\n");
        return 1;
    }
    luaL_openlibs(L);

    if (luaL_loadfile(L, input_path) != 0) {
        fprintf(stderr, "compilation error: %s\n", lua_tostring(L, -1));
        lua_close(L);
        return 1;
    }

    LuaBuffer output = { 0 };
    if (lua_dump(L, LuaBufferWriter, &output) != 0) {
        fprintf(stderr, "dump error: Failed to generate bytecode for '%s'.\n", input_path);
        free(output.data);
        lua_close(L);
        return 1;
    }

    lua_close(L);
    *buffer = output.data;
    *size = output.size;
    return 0;
}
