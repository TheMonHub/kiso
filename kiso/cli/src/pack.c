// Copyright 2026 Podchara Phanthakhot
// SPDX-License-Identifier: Apache-2.0

#include "pack.h"

#include "kiso/kaf.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>
#include <dirent.h>

#include "hook.h"
#include "kiso/common.h"
#include "kiso/kiso_magic.h"
#include "kiso/osal.h"

#ifdef _WIN32
#define MKDIR(path) _mkdir(path)
#else
#define MKDIR(path) mkdir(path, 0755)
#endif

#include "miniz.h"
#include "kiso/clua.h"

#define PATH_BUFFER_SIZE 4096

#define LOG_VERBOSE(verbose, fmt, ...) \
    if (verbose) { \
        printf("[VERBOSE] " fmt "\n", ##__VA_ARGS__); \
    } \
    (void)0

#define PrintZipError(message, zip) \
    fprintf(stderr, "error: %s: %s\n", message, mz_zip_get_error_string(mz_zip_get_last_error(zip)))

static int AddArchiveBuffer(mz_zip_archive *zip, const char *path, const void *buffer, size_t size, bool is_verbose) {
    LOG_VERBOSE(is_verbose, "Adding buffer entry '%s' (%zu bytes)", path, size);

    if (!mz_zip_writer_add_mem(zip, path, buffer, size, MZ_NO_COMPRESSION)) {
        PrintZipError("Failed to add buffer entry", zip);
        return 1;
    }

    return 0;
}

static int AddDirectoryEntry(mz_zip_archive *zip, const char *archive_path, bool is_verbose) {
    const size_t len = strlen(archive_path);
    char *directory_path = malloc(len + 2);

    if (directory_path == nullptr) {
        return 1;
    }

    snprintf(directory_path, len + 2, "%s/", archive_path);

    LOG_VERBOSE(is_verbose, "Adding directory '%s'", directory_path);

    const bool success = mz_zip_writer_add_mem(zip, directory_path, "", 0, MZ_NO_COMPRESSION);

    free(directory_path);

    if (!success) {
        PrintZipError("Failed to add directory", zip);
        return 1;
    }

    return 0;
}

static bool ShouldSkipArchivePath(const char *archive_path) {
    if (strncmp(archive_path, "lib/bin", 7) == 0 ||
        strncmp(archive_path, "lib/lib/luarocks", 16) == 0) {
        return true;
    }

    return false;
}

static int AddArchivePathRecursive(mz_zip_archive *zip, const char *archive_path, const char *disk_path, bool process_lua, bool is_code_dir, bool is_verbose) {
    if (ShouldSkipArchivePath(archive_path)) {
        LOG_VERBOSE(is_verbose, "Skipping excluded path '%s'", archive_path);
        return 0;
    }

    const KisoPathType type = GetPathType(disk_path);

    if (type == kPathNotFound) {
        fprintf(stderr, "error: Cannot access '%s'\n", disk_path);
        return 1;
    }

    if (type == kPathDirectory) {
        LOG_VERBOSE(is_verbose, "Scanning directory '%s' -> archive prefix '%s'", disk_path, archive_path);

        if (AddDirectoryEntry(zip, archive_path, is_verbose) != 0) {
            return 1;
        }

        DIR *dir = opendir(disk_path);

        if (dir == nullptr) {
            fprintf(stderr, "error: Cannot open directory '%s': %s\n", disk_path, strerror(errno));
            return 1;
        }

        int result = 0;
        struct dirent *item;

        while ((item = readdir(dir)) != nullptr) {
            if (strcmp(item->d_name, ".") == 0 || strcmp(item->d_name, "..") == 0) {
                continue;
            }

            char *child_disk_path = JoinPath(disk_path, item->d_name);
            char *child_archive_path = JoinPath(archive_path, item->d_name);

            if (child_disk_path == nullptr || child_archive_path == nullptr) {
                fprintf(stderr, "error: Failed to allocate path\n");
                free(child_disk_path);
                free(child_archive_path);
                result = 1;
                break;
            }

            result = AddArchivePathRecursive(zip, child_archive_path, child_disk_path, process_lua, is_code_dir, is_verbose);

            free(child_disk_path);
            free(child_archive_path);

            if (result != 0) {
                break;
            }
        }

        closedir(dir);
        return result;
    }

    if (type != kPathFile) {
        LOG_VERBOSE(is_verbose, "Skipping unsupported file '%s'", disk_path);
        return 0;
    }

    char *final_path = strdup(archive_path);

    if (final_path == nullptr) {
        return 1;
    }

    bool is_lua = false;

    if (is_code_dir) {
        char *ext = strrchr(final_path, '.');

        if (ext == nullptr || (strcmp(ext, ".lua") != 0 && strcmp(ext, ".luac") != 0)) {
            fprintf(stderr, "error: Unsupported file extension in '%s'\n", disk_path);
            free(final_path);
            return 1;
        }
        is_lua = strcmp(ext, ".lua") == 0;
        *ext = '\0';
    }

    LOG_VERBOSE(is_verbose, "Adding '%s' -> '%s'", disk_path, final_path);

    int result = 0;

    if (is_lua && process_lua) {
        char *bytecode = nullptr;
        size_t bytecode_size = 0;

        if (CompileLuaToBuffer(disk_path, &bytecode, &bytecode_size) != 0) {
            fprintf(stderr, "error: Failed to compile Lua file '%s'\n", disk_path);
            free(final_path);
            return 1;
        }

        LOG_VERBOSE(is_verbose, "Compiled %s -> %s", disk_path, final_path);

        if (AddArchiveBuffer(zip, final_path, bytecode, bytecode_size, is_verbose) != 0) {
            result = 1;
        }
        free(bytecode);
    } else {
        if (!mz_zip_writer_add_file(zip, final_path, disk_path, nullptr, 0, MZ_NO_COMPRESSION)) {
            PrintZipError("Failed to add file", zip);
            result = 1;
        }
    }

    free(final_path);
    return result;
}

static int ValidateSourceDirectory(const char *disk_path) {
    DIR *dir = opendir(disk_path);

    if (dir == nullptr) {
        fprintf(stderr,
                "error: Cannot open source directory '%s': %s\n",
                disk_path, strerror(errno));
        return 1;
    }

    struct dirent *item;
    int result = 0;
    while ((item = readdir(dir)) != nullptr) {
        if (strcmp(item->d_name, ".") == 0 ||
            strcmp(item->d_name, "..") == 0) {
            continue;
        }

        char *child_path = JoinPath(disk_path, item->d_name);
        if (child_path == nullptr) {
            fprintf(stderr, "error: Failed to allocate path\n");
            result = 1;
            break;
        }

        const KisoPathType type = GetPathType(child_path);

        if (type == kPathNotFound) {
            fprintf(stderr, "error: Cannot access '%s': %s\n", child_path, strerror(errno));
            free(child_path);
            result = 1;
            break;
        }

        if (type != kPathDirectory) {
            free(child_path);
            continue;
        }

        result = ValidateSourceDirectory(child_path);
        free(child_path);
        if (result != 0) {
            break;
        }
    }

    closedir(dir);
    if (result != 0) {
        return result;
    }

    dir = opendir(disk_path);
    if (dir == nullptr) {
        return 1;
    }

    while ((item = readdir(dir)) != nullptr) {
        const size_t len = strlen(item->d_name);
        if (len <= 4 ||
            strcmp(item->d_name + len - 4, ".lua") != 0) {
            continue;
        }
        char *bytecode_name = malloc(len + 3);
        if (bytecode_name == nullptr) {
            result = 1;
            break;
        }
        memcpy(bytecode_name, item->d_name, len - 4);
        memcpy(bytecode_name + len - 4, ".luac", 7);

        char *bytecode_path = JoinPath(disk_path, bytecode_name);
        if (bytecode_path == nullptr) {
            free(bytecode_name);
            result = 1;
            break;
        }

        struct stat st;
        if (GetPathType(bytecode_path) == kPathFile) {
            fprintf(stderr,
                    "error: Conflicting Lua source and bytecode files:\n"
                    "       '%s'\n"
                    "       '%s'\n",
                    item->d_name, bytecode_name);
            result = 1;
        }

        free(bytecode_name);
        free(bytecode_path);

        if (result != 0) {
            break;
        }
    }
    closedir(dir);
    return result;
}

static int AddProjectToArchive(mz_zip_archive *zip, const char *path, const KisoConfig *project_conf, bool is_verbose) {
    int result = 1;
    char *temp_path = JoinPath(path, "assets");

    if (temp_path == nullptr) {
        fprintf(stderr, "error: Failed to allocate memory for project path\n");
        goto cleanup;
    }

    if (GetPathType(temp_path) != kPathNotFound) {
        if (AddArchivePathRecursive(zip, "data", temp_path, false, false, is_verbose) != 0) {
            goto cleanup;
        }
    }

    free(temp_path);
    temp_path = JoinPath(path, "lua_modules");

    if (temp_path == nullptr) {
        goto cleanup;
    }

    if (GetPathType(temp_path) != kPathNotFound) {
        if (AddArchivePathRecursive(zip, "lib", temp_path, false, false, is_verbose) != 0) {
            goto cleanup;
        }
    }

    free(temp_path);
    temp_path = JoinPath(path, "src");

    if (temp_path == nullptr) {
        goto cleanup;
    }

    if (project_conf->is_bytecode) {
        if (ValidateSourceDirectory(temp_path) != 0) {
            fprintf(stderr,
                    "error: Source code validation failed\n");
            goto cleanup;
        }
        if (AddArchivePathRecursive(zip, "code", temp_path, true, true, is_verbose) != 0) {
            goto cleanup;
        }
    } else {
        if (AddArchivePathRecursive(zip, "code", temp_path, false, true, is_verbose) != 0) {
            goto cleanup;
        }
    }

    KisoManifest manifest = {
        .indent = {
            .magic = KISO_MAGIC,
            .version = kKisoVersion1
        },
        .luajit_timestamp = LUAJIT_TIMESTAMP,
        .is_bytecode = project_conf->is_bytecode
    };

    strncpy(manifest.entry_point, project_conf->entry_point, sizeof(manifest.entry_point) - 1);
    manifest.entry_point[sizeof(manifest.entry_point) - 1] = '\0';

    LOG_VERBOSE(is_verbose, "Writing manifest (version=%d, luajit_timestamp=%llu, entry_point='%s')",
                manifest.indent.version, (unsigned long long)manifest.luajit_timestamp, manifest.entry_point);

    if (AddArchiveBuffer(zip, "manifest", &manifest, sizeof(manifest), is_verbose) != 0) {
        goto cleanup;
    }

    result = 0;

cleanup:
    free(temp_path);
    return result;
}


int PackProject(const char *path, const char *out_path, const KisoConfig *project_conf, bool is_verbose) {
    int result = 1;
    mz_zip_archive zip = {0};
    bool archive_opened = false;

    char *temp_path = JoinPath(path, "hook.lua");

    if (temp_path == nullptr) {
        fprintf(stderr, "error: Failed to allocate memory for project hook path\n");
        goto cleanup;
    }

    if (GetPathType(temp_path) == kPathFile) {
        LOG_VERBOSE(is_verbose, "Found project's hook.lua at '%s'", temp_path);
        if (RunPackHook(path, temp_path)) {
            fprintf(stderr, "error: Pack hook failed to run\n");
            goto cleanup;
        }
    }

    LOG_VERBOSE(is_verbose, "Creating ZIP archive at '%s'", out_path);

    if (!mz_zip_writer_init_file(&zip, out_path, 0)) {
        PrintZipError("Failed to create kiso archive", &zip);
        goto cleanup;
    }

    archive_opened = true;

    if (AddProjectToArchive(&zip, path, project_conf, is_verbose) != 0) {
        goto cleanup;
    }

    result = 0;

cleanup:
    free(temp_path);
    if (archive_opened) {
        LOG_VERBOSE(is_verbose, "Finalizing and closing archive");

        if (!mz_zip_writer_finalize_archive(&zip)) {
            PrintZipError("Failed to finalize archive", &zip);
            result = 1;
        }

        if (!mz_zip_writer_end(&zip)) {
            fprintf(stderr, "error: Failed to close archive writer\n");
            result = 1;
        }
    }

    if (result == 0) {
        printf("Packed the archive at %s\n", out_path);
    }

    return result;
}

// Please remember to call mz_free(output);
int PackProjectToBuffer(const char *path, char **buffer_out, size_t *buffer_size, const KisoConfig *project_conf, bool is_verbose) {
    int result = 1;
    mz_zip_archive zip = {0};
    bool archive_opened = false;
    void *output = nullptr;
    size_t output_size = 0;

    *buffer_out = nullptr;
    *buffer_size = 0;

    char *temp_path = JoinPath(path, "hook.lua");

    if (temp_path == nullptr) {
        fprintf(stderr, "error: Failed to allocate memory for project hook path\n");
        goto cleanup;
    }

    if (GetPathType(temp_path) == kPathFile) {
        LOG_VERBOSE(is_verbose, "Found project's hook.lua at '%s'", temp_path);
        if (RunPackHook(path, temp_path)) {
            fprintf(stderr, "error: Pack hook failed to run\n");
            goto cleanup;
        }
    }

    LOG_VERBOSE(is_verbose, "Creating ZIP archive in memory");

    if (!mz_zip_writer_init_heap(&zip, 0, 0)) {
        PrintZipError("Failed to create memory archive", &zip);
        goto cleanup;
    }

    archive_opened = true;

    if (AddProjectToArchive(&zip, path, project_conf, is_verbose) != 0) {
        goto cleanup;
    }

    if (!mz_zip_writer_finalize_heap_archive(&zip, &output, &output_size)) {
        PrintZipError("Failed to finalize memory archive", &zip);
        goto cleanup;
    }

    result = 0;

cleanup:
    free(temp_path);
    if (archive_opened) {
        if (!mz_zip_writer_end(&zip)) {
            fprintf(stderr, "error: Failed to close memory archive\n");
            result = 1;
        }
    }

    if (result == 0) {
        *buffer_out = output;
        *buffer_size = output_size;
        LOG_VERBOSE(is_verbose, "Packed archive into memory (%zu bytes)", output_size);
    } else {
        mz_free(output);
    }

    return result;
}
