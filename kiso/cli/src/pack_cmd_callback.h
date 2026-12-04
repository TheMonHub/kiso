// Copyright 2026 Podchara Phanthakhot
// SPDX-License-Identifier: Apache-2.0

#ifndef PACK_CMD_CALLBACK_H
#define PACK_CMD_CALLBACK_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <lua5.1/lua.h>
#include <lua5.1/lualib.h>
#include <lua5.1/lauxlib.h>

#include "args.h"
#include "archive.h"
#include "archive_entry.h"
#include "kiso/yaml_conf_parser.h"
#include "kiso/kaf.h"

#define LOG_VERBOSE(verbose, fmt, ...) \
    do { \
        if (verbose) { \
            printf("[VERBOSE] " fmt "\n", ##__VA_ARGS__); \
        } \
    } while (0)

static int AddArchiveBuffer(struct archive *tar, const char *path, const void *buffer, size_t size, bool is_verbose) {
    if (size > INT64_MAX) {
        fprintf(stderr, "error: Buffer size exceeds maximum archive entry size\n");
        return 1;
    }

    LOG_VERBOSE(is_verbose, "Adding buffer entry '%s' (%zu bytes)", path, size);

    struct archive_entry *entry = archive_entry_new();

    if (entry == nullptr) {
        return 1;
    }

    archive_entry_set_pathname(entry, path);
    archive_entry_set_filetype(entry, AE_IFREG);
    archive_entry_set_perm(entry, 0644);
    archive_entry_set_size(entry, (la_int64_t)size);

    if (archive_write_header(tar, entry) != ARCHIVE_OK) {
        fprintf(stderr, "error: %s\n", archive_error_string(tar));
        archive_entry_free(entry);
        return 1;
    }

    const unsigned char *data = buffer;
    size_t offset = 0;

    while (offset < size) {
        const la_ssize_t written = archive_write_data(tar, data + offset, size - offset);
        if (written <= 0) {
            fprintf(stderr, "error: %s\n", archive_error_string(tar));
            archive_entry_free(entry);
            return 1;
        }
        offset += written;
    }

    archive_entry_free(entry);
    return 0;
}

static int AddArchivePath(struct archive *tar, const char *archive_path, const char *disk_path, bool is_verbose) {
    LOG_VERBOSE(is_verbose, "Scanning directory '%s' -> archive prefix '%s'", disk_path, archive_path);

    struct archive *disk = archive_read_disk_new();
    if (disk == NULL) {
        return 1;
    }

    archive_read_disk_set_symlink_physical(disk);

    if (archive_read_disk_open(disk, disk_path) != ARCHIVE_OK) {
        fprintf(stderr, "error (%s): %s\n", disk_path, archive_error_string(disk));
        archive_read_free(disk);
        return 1;
    }

    struct archive_entry *entry = archive_entry_new();
    if (entry == NULL) {
        archive_read_close(disk);
        archive_read_free(disk);
        return 1;
    }

    const size_t base_len = strlen(disk_path);
    char final_path[1024];
    int result = 0;

    while (archive_read_next_header2(disk, entry) == ARCHIVE_OK) {
        archive_read_disk_descend(disk);

        const char *current_path = archive_entry_pathname(entry);
        const char *rel_path = current_path + base_len;
        while (*rel_path == '/' || *rel_path == '\\') {
            rel_path++;
        }

        if (*rel_path == '\0') {
            if (archive_path[0] == '\0') {
                archive_entry_clear(entry);
                continue;
            }
            snprintf(final_path, sizeof(final_path), "%s", archive_path);
        } else if (archive_path[0] != '\0') {
            snprintf(final_path, sizeof(final_path), "%s/%s", archive_path, rel_path);
        } else {
            snprintf(final_path, sizeof(final_path), "%s", rel_path);
        }

        for (char *p = final_path; *p; ++p) {
            if (*p == '\\') *p = '/';
        }

        LOG_VERBOSE(is_verbose, "Adding '%s' -> '%s' (%lld bytes)",
                    archive_entry_sourcepath(entry),
                    final_path,
                    (long long)archive_entry_size(entry));

        archive_entry_set_pathname(entry, final_path);
        archive_entry_set_perm(entry, 0755);

        if (archive_write_header(tar, entry) != ARCHIVE_OK) {
            fprintf(stderr, "error: %s\n", archive_error_string(tar));
            result = 1;
            break;
        }

        if (archive_entry_size(entry) > 0) {
            FILE *fp = fopen(archive_entry_sourcepath(entry), "rb");
            if (fp == NULL) {
                perror("Failed to open file");
                result = 1;
                break;
            }

            char buff[8192];
            size_t len;
            while ((len = fread(buff, 1, sizeof(buff), fp)) > 0) {
                if (archive_write_data(tar, buff, len) < 0) {
                    fprintf(stderr, "error: %s\n", archive_error_string(tar));
                    result = 1;
                    break;
                }
            }
            fclose(fp);
            if (result != 0) break;
        }

        archive_entry_clear(entry);
    }

    archive_entry_free(entry);
    archive_read_close(disk);
    archive_read_free(disk);
    return result;
}

const char *FileExt(const char *filename) {
    const char *dot = strrchr(filename, '.');
    if (!dot) {
        return "";
    }
    if (dot == filename || *(dot - 1) == '/' || *(dot - 1) == '\\') {
        return "";
    }
    return dot + 1;
}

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

static int CompileLuaToBuffer(const char *input_path, char **buffer, size_t *size) {
    *buffer = NULL;
    *size = 0;
    lua_State *L = luaL_newstate();
    if (!L) {
        fprintf(stderr, "Error: Failed to create Lua state.\n");
        return 1;
    }
    luaL_openlibs(L);

    if (luaL_loadfile(L, input_path) != 0) {
        fprintf(stderr, "Compilation Error: %s\n", lua_tostring(L, -1));
        lua_close(L);
        return 1;
    }

    LuaBuffer output = { 0 };
    if (lua_dump(L, LuaBufferWriter, &output) != 0) {
        fprintf(stderr, "Dump Error: Failed to generate bytecode for '%s'.\n", input_path);
        free(output.data);
        lua_close(L);
        return 1;
    }

    lua_close(L);
    *buffer = output.data;
    *size = output.size;
    return 0;
}

static int WriteArchiveData(struct archive *tar, const void *data, size_t size) {
    const unsigned char *bytes = data;
    size_t offset = 0;
    while (offset < size) {
        const la_ssize_t written = archive_write_data(tar, bytes + offset, size - offset);
        if (written <= 0) {
            return 1;
        }
        offset += (size_t)written;
    }
    return 0;
}

static int AddLuaToArchive(struct archive *tar, const char *archive_path, const char *src_path, bool is_verbose) {
    LOG_VERBOSE(is_verbose, "Scanning directory '%s' -> archive prefix '%s'", src_path, archive_path);

    struct archive *disk = archive_read_disk_new();
    if (disk == NULL) {
        return 1;
    }

    archive_read_disk_set_symlink_physical(disk);

    if (archive_read_disk_open(disk, src_path) != ARCHIVE_OK) {
        fprintf(stderr, "error (%s): %s\n", src_path, archive_error_string(disk));
        archive_read_free(disk);
        return 1;
    }

    struct archive_entry *entry = archive_entry_new();
    if (entry == NULL) {
        archive_read_close(disk);
        archive_read_free(disk);
        return 1;
    }

    const size_t base_len = strlen(src_path);
    char final_path[1024];
    char modified_path[1024];
    int result = 0;
    while (archive_read_next_header2(disk, entry) == ARCHIVE_OK) {
        archive_read_disk_descend(disk);

        const char *current_path = archive_entry_pathname(entry);
        const char *source_path = archive_entry_sourcepath(entry);
        const char *rel_path = current_path + base_len;
        while (*rel_path == '/' || *rel_path == '\\') {
            rel_path++;
        }

        int path_length;
        if (*rel_path == '\0') {
            if (archive_path[0] == '\0') {
                archive_entry_clear(entry);
                continue;
            }
            path_length = snprintf(final_path, sizeof(final_path), "%s", archive_path);
        } else if (archive_path[0] != '\0') {
            path_length = snprintf(final_path, sizeof(final_path), "%s/%s", archive_path, rel_path);
        } else {
            path_length = snprintf(final_path, sizeof(final_path), "%s", rel_path);
        }
        if (path_length < 0 || (size_t)path_length >= sizeof(final_path)) {
            fprintf(stderr, "error: Archive path is too long: %s\n", current_path);
            result = 1;
            break;
        }

        for (char *p = final_path; *p; ++p) {
            if (*p == '\\') *p = '/';
        }

        const bool is_this_file_lua = strcmp(FileExt(final_path), "lua") == 0;
        char *compiled_buffer = NULL;
        size_t content_size = (size_t)archive_entry_size(entry);
        if (is_this_file_lua && archive_entry_filetype(entry) != AE_IFDIR) {
            if (snprintf(modified_path, sizeof(modified_path), "%sc", final_path) < 0 ||
                strlen(final_path) + 1 >= sizeof(modified_path)) {
                fprintf(stderr, "error: Archive path is too long: %s\n", final_path);
                result = 1;
                break;
            }
            if (CompileLuaToBuffer(source_path, &compiled_buffer, &content_size) != 0) {
                result = 1;
                break;
            }
            archive_entry_set_size(entry, (la_int64_t)content_size);
        }

        LOG_VERBOSE(is_verbose, "Adding '%s' -> '%s' (%lld bytes)",
                    archive_entry_sourcepath(entry),
                    final_path,
                    (long long)archive_entry_size(entry));
        if (is_this_file_lua && archive_entry_filetype(entry) != AE_IFDIR) {
            archive_entry_set_pathname(entry, modified_path);
        } else {
            archive_entry_set_pathname(entry, final_path);
        }
        archive_entry_set_perm(entry, 0755);

        if (archive_write_header(tar, entry) != ARCHIVE_OK) {
            fprintf(stderr, "error: %s\n", archive_error_string(tar));
            free(compiled_buffer);
            result = 1;
            break;
        }

        if (content_size > 0) {
            if (compiled_buffer != NULL) {
                if (WriteArchiveData(tar, compiled_buffer, content_size) != 0) {
                    fprintf(stderr, "error: %s\n", archive_error_string(tar));
                    free(compiled_buffer);
                    result = 1;
                    break;
                }
                free(compiled_buffer);
            } else {
                FILE *fp = fopen(source_path, "rb");
                if (fp == NULL) {
                    perror("Failed to open file");
                    result = 1;
                    break;
                }

                char buff[8192];
                size_t len;
                while ((len = fread(buff, 1, sizeof(buff), fp)) > 0) {
                    if (WriteArchiveData(tar, buff, len) != 0) {
                        fprintf(stderr, "error: %s\n", archive_error_string(tar));
                        result = 1;
                        break;
                    }
                }
                fclose(fp);
                if (result != 0) break;
            }
        }

        archive_entry_clear(entry);
    }

    archive_entry_free(entry);
    archive_read_close(disk);
    archive_read_free(disk);
    return result;
}

static int PackCmdCallback(char* cmd_name, ArgParser* cmd_parser) {
    (void)cmd_name;

    const int args_i = ap_count_args(cmd_parser);
    if (args_i > 1) {
        fprintf(stderr, "error: Too many arguments\n");
        return 1;
    }

    const bool is_verbose = ap_found(cmd_parser, "verbose");
    LOG_VERBOSE(is_verbose, "Verbose logging enabled");

    FILE *project_conf_file;
    const char *path = ".";
    if (args_i > 0) {
        path = ap_get_arg_at_index(cmd_parser, 0);
        const size_t temp_str_size = strlen(path) + 11; // "/kiso.yaml\0" = 11 bytes
        char *temp_str = malloc(temp_str_size);
        if (temp_str == nullptr) {
            fprintf(stderr, "error: Failed to allocate memory for path\n");
            return 1;
        }
        snprintf(temp_str, temp_str_size, "%s/kiso.yaml", path);
        LOG_VERBOSE(is_verbose, "Opening project config at '%s'", temp_str);
        project_conf_file = fopen(temp_str, "r");
        free(temp_str);
    } else {
        LOG_VERBOSE(is_verbose, "Opening project config at './kiso.yaml'");
        project_conf_file = fopen("kiso.yaml", "r");
    }

    if (!project_conf_file) {
        fprintf(stderr, "error: Failed to open kiso.yaml\n");
        return 1;
    }

    KisoConfig project_conf = { 0 };
    if (!parse_yaml_config(project_conf_file, &project_conf)) {
        fprintf(stderr, "error: Failed to parse kiso.yaml\n");
        fclose(project_conf_file);
        return 1;
    }
    fclose(project_conf_file);

    LOG_VERBOSE(is_verbose, "Loaded config: name='%s', entry_point='%s'",
                project_conf.name, project_conf.entry_point);

    struct archive *tar = archive_write_new();
    if (tar == nullptr) {
        fprintf(stderr, "error: Failed to create kiso archive\n");
        FreeConfig(&project_conf);
        return 1;
    }
    if (archive_write_set_format_ustar(tar) != ARCHIVE_OK) {
        fprintf(stderr, "error: Failed to create kiso archive\n");
        archive_write_free(tar);
        FreeConfig(&project_conf);
        return 1;
    }
    archive_write_add_filter_none(tar);

    const size_t out_path_size = strlen(path) + 8 + strlen(project_conf.name) + 6; // "/output/" + ".kiso\0"
    char *out_path = malloc(out_path_size);
    if (out_path == nullptr) {
        fprintf(stderr, "error: Failed to allocate memory for output path\n");
        archive_write_free(tar);
        FreeConfig(&project_conf);
        return 1;
    }

    snprintf(out_path, out_path_size, "%s/output/%s.kiso", path, project_conf.name);
    LOG_VERBOSE(is_verbose, "Creating USTAR archive at '%s'", out_path);

    if (archive_write_open_filename(tar, out_path)) {
        fprintf(stderr, "error: Failed to create kiso archive\n");
        archive_write_free(tar);
        free(out_path);
        FreeConfig(&project_conf);
        return 1;
    }

    const size_t code_path_size = strlen(path) + 6; // "/src\0"
    char *code_path = malloc(code_path_size);
    if (code_path == nullptr) {
        fprintf(stderr, "error: Failed to allocate memory for code path\n");
        archive_write_free(tar);
        free(out_path);
        FreeConfig(&project_conf);
        return 1;
    }
    snprintf(code_path, code_path_size, "%s/src", path);
    if (AddLuaToArchive(tar, "code", code_path, is_verbose) != 0) {
        fprintf(stderr, "error: Failed to add project code to archive\n");
        archive_write_free(tar);
        free(out_path);
        free(code_path);
        FreeConfig(&project_conf);
        return 1;
    }
    free(code_path);

    const size_t data_path_size = strlen(path) + 9; // "/assets\0"
    char *data_path = malloc(data_path_size);
    if (data_path == nullptr) {
        fprintf(stderr, "error: Failed to allocate memory for data path\n");
        archive_write_free(tar);
        free(out_path);
        FreeConfig(&project_conf);
        return 1;
    }
    snprintf(data_path, data_path_size, "%s/assets", path);
    AddArchivePath(tar, "data", data_path, is_verbose);
    free(data_path);

    KisoManifest manifest = {
        .indent = (KisoIndent) {
            .magic = KISO_MAGIC,
            .version = kKisoVersion1
        },
        .luajit_timestamp = LUAJIT_TIMESTAMP
    };
    strncpy(manifest.entry_point, project_conf.entry_point, sizeof(manifest.entry_point) - 1);
    manifest.entry_point[sizeof(manifest.entry_point) - 1] = '\0';

    LOG_VERBOSE(is_verbose, "Writing manifest (version=%d, luajit_timestamp=%llu, entry_point='%s')",
                manifest.indent.version,
                (unsigned long long)manifest.luajit_timestamp,
                manifest.entry_point);
    AddArchiveBuffer(tar, "manifest", &manifest, sizeof(manifest), is_verbose);

    // TODO: Compile shaders

    // TODO: LuaRocks integration using system()

    LOG_VERBOSE(is_verbose, "Finalizing and closing archive");
    archive_write_close(tar);
    archive_write_free(tar);
    printf("Packed the archive at %s\n", out_path);
    free(out_path);
    FreeConfig(&project_conf);
    return 0;
}

#undef LOG_VERBOSE

#endif // PACK_CMD_CALLBACK_H
