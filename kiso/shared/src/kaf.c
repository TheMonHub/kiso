// Copyright 2026 Podchara Phanthakhot
// SPDX-License-Identifier: Apache-2.0

#include "kiso/kaf.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#include "archive.h"
#include "archive_entry.h"
#include "kiso/clua.h"

#define ARCHIVE_READ_BLOCK_SIZE 10240
#define PATH_BUFFER_SIZE 4096

#define LOG_VERBOSE(verbose, fmt, ...) \
    if (verbose) { \
        printf("[VERBOSE] " fmt "\n", ##__VA_ARGS__); \
    } \
    (void)0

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
    if (disk == nullptr) {
        return 1;
    }

    archive_read_disk_set_symlink_physical(disk);

    if (archive_read_disk_open(disk, disk_path) != ARCHIVE_OK) {
        fprintf(stderr, "error (%s): %s\n", disk_path, archive_error_string(disk));
        archive_read_free(disk);
        return 1;
    }

    struct archive_entry *entry = archive_entry_new();
    if (entry == nullptr) {
        archive_read_close(disk);
        archive_read_free(disk);
        return 1;
    }

    const size_t base_len = strlen(disk_path);
    char final_path[PATH_BUFFER_SIZE];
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
            if (fp == nullptr) {
                perror("Failed to open file");
                result = 1;
                break;
            }

            char buff[8192];

            while (true) {
                const size_t len = fread(buff, 1, sizeof(buff), fp);

                if (len > 0) {
                    if (archive_write_data(tar, buff, len) < 0) {
                        fprintf(stderr, "error: %s\n", archive_error_string(tar));
                        result = 1;
                        break;
                    }
                }
                if (ferror(fp)) {
                    perror("Failed to read file");
                    result = 1;
                    break;
                }
                if (feof(fp)) {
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

// Duplicate code go brr

static int AddArchivePathAndProcessLua(
    struct archive *tar,
    const char *archive_path,
    const char *disk_path,
    bool is_verbose
) {
    LOG_VERBOSE(is_verbose, "Scanning directory '%s' -> archive prefix '%s'",
                disk_path, archive_path);

    struct archive *disk = archive_read_disk_new();
    if (disk == nullptr) {
        return 1;
    }

    archive_read_disk_set_symlink_physical(disk);

    if (archive_read_disk_open(disk, disk_path) != ARCHIVE_OK) {
        fprintf(stderr, "error (%s): %s\n",
                disk_path, archive_error_string(disk));
        archive_read_free(disk);
        return 1;
    }

    struct archive_entry *entry = archive_entry_new();
    if (entry == nullptr) {
        archive_read_close(disk);
        archive_read_free(disk);
        return 1;
    }

    const size_t base_len = strlen(disk_path);
    char final_path[PATH_BUFFER_SIZE];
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
            if (*p == '\\') {
                *p = '/';
            }
        }

        const char *entry_path = archive_entry_sourcepath(entry);
        bool is_directory = archive_entry_filetype(entry) == AE_IFDIR;

        char *bytecode = nullptr;
        size_t bytecode_size = 0;
        bool is_lua = false;

        if (!is_directory) {
            const char *ext = strrchr(final_path, '.');

            if (ext == nullptr) {
                fprintf(stderr, "error: File '%s' has no extension\n",
                        entry_path);
                result = 1;
                break;
            }

            if (strcmp(ext, ".lua") == 0) {
                is_lua = true;

                const size_t len = strlen(final_path);

                if (len + 4 >= sizeof(final_path)) {
                    fprintf(stderr, "error: Archive path too long: '%s'\n", final_path);
                    result = 1;
                    break;
                }

                strncat(final_path, "bc", 2);

                if (CompileLuaToBuffer(entry_path, &bytecode, &bytecode_size) != 0) {
                    fprintf(stderr, "error: Failed to compile Lua file '%s'\n", entry_path);
                    result = 1;
                    break;
                }

                LOG_VERBOSE(is_verbose, "Compiled %s -> %s", entry_path, final_path);

                if (bytecode_size > INT64_MAX) {
                    fprintf(stderr, "error: Bytecode size is bigger than INT64_MAX\n");
                    result = 1;
                    break;
                }

                archive_entry_set_size(entry, (la_int64_t) bytecode_size);

            } else if (strcmp(ext, ".luabc") == 0) {
                is_lua = false;
            } else {
                fprintf(stderr, "error: Unsupported file extension in '%s'\n", entry_path);
                result = 1;
                break;
            }
        }

        LOG_VERBOSE(is_verbose, "Adding '%s' -> '%s' (%lld bytes)",
                    entry_path, final_path,
                    (long long)archive_entry_size(entry));

        archive_entry_set_pathname(entry, final_path);
        archive_entry_set_perm(entry, 0755);

        if (archive_write_header(tar, entry) != ARCHIVE_OK) {
            fprintf(stderr, "error: %s\n", archive_error_string(tar));
            free(bytecode);
            result = 1;
            break;
        }

        if (is_lua) {
            if (archive_write_data(tar, bytecode, bytecode_size) < 0) {
                fprintf(stderr, "error: %s\n", archive_error_string(tar));
                free(bytecode);
                result = 1;
                break;
            }
            free(bytecode);
        } else if (!is_directory) {
            char buffer[8192];
            size_t bytes_read;
            FILE *fp = fopen(entry_path, "rb");
            if (fp == nullptr) {
                fprintf(stderr, "error: Cannot open '%s'\n", entry_path);
                result = 1;
                break;
            }
            while ((bytes_read = fread(buffer, 1, sizeof(buffer), fp)) > 0) {
                if (archive_write_data(tar, buffer, bytes_read) < 0) {
                    fprintf(stderr, "error: %s\n",
                            archive_error_string(tar));
                    result = 1;
                    break;
                }
                if (bytes_read < sizeof(buffer)) {
                    if (ferror(fp)) {
                        fprintf(stderr, "error: Failed to read file\n");
                        result = 1;
                        break;
                    }
                    if (feof(fp)) {
                        break;
                    }
                }
            }
            fclose(fp);
            if (result != 0) {
                break;
            }
        }
        archive_entry_clear(entry);
    }
    archive_entry_free(entry);
    archive_read_close(disk);
    archive_read_free(disk);
    return result;
}


static int AddProjectToArchive(struct archive *tar, const char *path, const KisoConfig *project_conf, bool is_verbose) {
    int result = 1;
    char *temp_path;

    const size_t temp_path_size = strlen(path) + sizeof("/shaders");

    temp_path = malloc(temp_path_size);

    if (temp_path == nullptr) {
        fprintf(stderr, "error: Failed to allocate memory for project path\n");
        goto cleanup;
    }

    snprintf(temp_path, temp_path_size, "%s/assets", path);

    if (AddArchivePath(tar, "data", temp_path, is_verbose) != 0) {
        goto cleanup;
    }

    snprintf(temp_path, temp_path_size, "%s/extern", path);

    if (AddArchivePath(tar, "extern", temp_path, is_verbose) != 0) {
        goto cleanup;
    }

    snprintf(temp_path, temp_path_size, "%s/src", path);

    if (project_conf->is_bytecode) {
        if (AddArchivePathAndProcessLua(
                tar, "code", temp_path, is_verbose) != 0) {
            goto cleanup;
        }
    } else {
        if (AddArchivePath(tar, "code", temp_path, is_verbose) != 0) {
            goto cleanup;
        }
    }

    // TODO: Compile Shaders

    KisoManifest manifest = {
        .indent = {
            .magic = KISO_MAGIC,
            .version = kKisoVersion1
        },
        .luajit_timestamp = LUAJIT_TIMESTAMP,
        .is_bytecode = project_conf->is_bytecode
    };

    strncpy(
        manifest.entry_point,
        project_conf->entry_point,
        sizeof(manifest.entry_point) - 1
    );

    manifest.entry_point[sizeof(manifest.entry_point) - 1] = '\0';

    LOG_VERBOSE(
        is_verbose,
        "Writing manifest (version=%d, luajit_timestamp=%llu, entry_point='%s')",
        manifest.indent.version,
        (unsigned long long)manifest.luajit_timestamp,
        manifest.entry_point
    );

    if (AddArchiveBuffer(
            tar,
            "manifest",
            &manifest,
            sizeof(manifest),
            is_verbose
        ) != 0) {
        goto cleanup;
    }

    result = 0;

cleanup:
    free(temp_path);
    return result;
}


int PackProject(const char *path, const char *out_path, const KisoConfig *project_conf, bool is_verbose) {
    int result = 1;
    struct archive *tar;
    char *temp_path = nullptr;
    bool archive_opened = false;

    LOG_VERBOSE(is_verbose, "Creating USTAR archive at '%s'", out_path);

    tar = archive_write_new();
    if (tar == nullptr) {
        fprintf(stderr, "error: Failed to create kiso archive\n");
        goto cleanup;
    }

    if (archive_write_set_format_ustar(tar) != ARCHIVE_OK ||
        archive_write_add_filter_none(tar) != ARCHIVE_OK) {
        fprintf(stderr, "error: Failed to configure kiso archive: %s\n",
                archive_error_string(tar));
        goto cleanup;
    }

    if (archive_write_open_filename(tar, out_path) != ARCHIVE_OK) {
        fprintf(stderr, "error: Failed to create kiso archive: %s\n",
                archive_error_string(tar));
        goto cleanup;
    }

    archive_opened = true;

    if (AddProjectToArchive(tar, path, project_conf, is_verbose) != 0) {
        goto cleanup;
    }

    result = 0;

cleanup:
    if (archive_opened) {
        LOG_VERBOSE(is_verbose, "Finalizing and closing archive");
        if (archive_write_close(tar) != ARCHIVE_OK) {
            fprintf(stderr, "error: Failed to finalize archive: %s\n", archive_error_string(tar));
            result = 1;
        }
    }

    if (tar != nullptr) {
        archive_write_free(tar);
    }

    free(temp_path);

    if (result == 0) {
        printf("Packed the archive at %s\n", out_path);
    }

    return result;
}


typedef struct {
    char *data;
    size_t size;
    size_t capacity;
} DynamicBuffer;


static la_ssize_t ArchiveWriteCallback(struct archive *tar, void *client_data, const void *buffer, size_t length) {
    const auto output = (DynamicBuffer *)client_data;

    if (length > SIZE_MAX - output->size) {
        archive_set_error(tar, ENOMEM, "Archive buffer size overflow");
        return -1;
    }

    const size_t required = output->size + length;

    if (required > output->capacity) {
        size_t new_capacity = output->capacity ?
            output->capacity : 4096;

        while (new_capacity < required) {
            if (new_capacity > SIZE_MAX / 2) {
                new_capacity = required;
                break;
            }

            new_capacity *= 2;
        }

        char *new_data = realloc(output->data, new_capacity);

        if (new_data == nullptr) {
            archive_set_error(tar, ENOMEM,
                              "Failed to grow archive buffer");
            return -1;
        }

        output->data = new_data;
        output->capacity = new_capacity;
    }

    memcpy(output->data + output->size, buffer, length);
    output->size += length;

    return (la_ssize_t)length;
}


static int ArchiveCloseCallback(struct archive *tar, void *client_data) {
    return ARCHIVE_OK;
}


int PackProjectToBuffer(const char *path, char **buffer_out, size_t *buffer_size, const KisoConfig *project_conf, bool is_verbose) {
    int result = 1;
    struct archive *tar;
    char *temp_path = nullptr;
    bool archive_opened = false;
    DynamicBuffer output = {0};
    *buffer_out = nullptr;
    *buffer_size = 0;

    LOG_VERBOSE(is_verbose, "Creating USTAR archive in memory");
    tar = archive_write_new();
    if (tar == nullptr) {
        fprintf(stderr, "error: Failed to create kiso archive\n");
        goto cleanup;
    }

    if (archive_write_set_format_ustar(tar) != ARCHIVE_OK || archive_write_add_filter_none(tar) != ARCHIVE_OK) {
        fprintf(stderr, "error: Failed to configure kiso archive: %s\n", archive_error_string(tar));
        goto cleanup;
    }

    if (archive_write_open(tar, &output, nullptr, ArchiveWriteCallback, ArchiveCloseCallback) != ARCHIVE_OK) {
        fprintf(stderr, "error: Failed to open memory archive: %s\n", archive_error_string(tar));
        goto cleanup;
    }
    archive_opened = true;

    if (AddProjectToArchive(tar, path, project_conf, is_verbose) != 0) {
        goto cleanup;
    }

    result = 0;

cleanup:

    if (archive_opened) {
        LOG_VERBOSE(is_verbose, "Finalizing memory archive");

        if (archive_write_close(tar) != ARCHIVE_OK) {
            fprintf(stderr, "error: Failed to finalize archive: %s\n", archive_error_string(tar));

            result = 1;
        }
    }

    if (tar != nullptr) {
        archive_write_free(tar);
    }

    free(temp_path);

    if (result == 0) {
        *buffer_out = output.data;
        *buffer_size = output.size;

        output.data = nullptr;
        LOG_VERBOSE(is_verbose, "Packed archive into memory (%zu bytes)", *buffer_size);
    }

    free(output.data);
    return result;
}

static int CopyArchiveData(struct archive *ar, struct archive *disk) {
    const void *buffer;
    size_t size;
    la_int64_t offset;

    while (true) {
        const int read_result = archive_read_data_block(
            ar, &buffer, &size, &offset
        );

        if (read_result == ARCHIVE_EOF) {
            return ARCHIVE_OK;
        }

        if (read_result != ARCHIVE_OK) {
            return read_result;
        }

        const la_ssize_t write_result = archive_write_data_block(
            disk, buffer, size, offset
        );

        if (write_result != ARCHIVE_OK) {
            return ARCHIVE_FATAL;
        }
    }
}

// TODO: In order to unpack the KAF we should use VFS instead of unpacking to a temporary folder to prevent people from
// Messing with the stuff. We should implement Virtual File System and then patch our Lua to be able to access to assets
// , code, shaders, etc. This is quite a big feature but it is necessary.
int UnpackProject(const char *archive_path, const char *out_path) {
    int result = 1;

    struct archive *ar = archive_read_new();
    struct archive *disk = archive_write_disk_new();

    if (ar == nullptr || disk == nullptr) {
        fprintf(stderr, "error: Failed to create archive reader/writer\n");
        goto cleanup;
    }

    archive_read_support_format_tar(ar);
    archive_read_support_filter_all(ar);

    if (archive_read_open_filename(ar, archive_path, ARCHIVE_READ_BLOCK_SIZE) != ARCHIVE_OK) {
        fprintf(stderr, "error: %s\n", archive_error_string(ar));
        goto cleanup;
    }

    struct archive_entry *entry;

    while (archive_read_next_header(ar, &entry) == ARCHIVE_OK) {
        const char *pathname = archive_entry_pathname(entry);

        char full_path[PATH_BUFFER_SIZE];

        snprintf(full_path, sizeof(full_path), "%s/%s", out_path, pathname);

        archive_entry_set_pathname(entry, full_path);

        if (archive_write_header(disk, entry) != ARCHIVE_OK) {
            fprintf(stderr, "error: %s\n", archive_error_string(disk));
            goto cleanup;
        }

        if (archive_entry_size(entry) > 0) {
            if (CopyArchiveData(ar, disk) != ARCHIVE_OK) {
                fprintf(stderr, "error: %s\n", archive_error_string(disk));
                goto cleanup;
            }
        }

        if (archive_write_finish_entry(disk) != ARCHIVE_OK) {
            fprintf(stderr, "error: %s\n", archive_error_string(disk));
            goto cleanup;
        }
    }

    result = 0;

cleanup:
    if (ar != nullptr) {
        archive_read_close(ar);
        archive_read_free(ar);
    }

    if (disk != nullptr) {
        archive_write_close(disk);
        archive_write_free(disk);
    }

    return result;
}