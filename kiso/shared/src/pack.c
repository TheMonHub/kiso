// Copyright 2026 Podchara Phanthakhot
// SPDX-License-Identifier: Apache-2.0

#include <kiso/pack.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "archive.h"
#include "archive_entry.h"
#include "kiso/kaf.h"
#include "kiso/clua.h"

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
    if (disk == NULL) {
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
            snprintf(final_path, sizeof(final_path), "%s/%s",
                     archive_path, rel_path);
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

        char *bytecode = NULL;
        size_t bytecode_size = 0;
        bool is_lua = false;

        if (!is_directory) {
            const char *ext = strrchr(final_path, '.');

            if (ext == NULL) {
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

                strcat(final_path, "bc");

                if (CompileLuaToBuffer(entry_path, &bytecode,
                                       &bytecode_size) != 0) {
                    fprintf(stderr, "error: Failed to compile Lua file '%s'\n", entry_path);
                    result = 1;
                    break;
                }

                LOG_VERBOSE(is_verbose, "Compiled %s -> %s", entry_path, final_path);

                archive_entry_set_size(entry, bytecode_size);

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
            ssize_t bytes_read;
            FILE *fp = fopen(entry_path, "rb");
            if (fp == NULL) {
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

int PackProject(const char *path, const KisoConfig *project_conf, bool is_verbose) {
    int result = 1;
    struct archive *tar = NULL;
    char *out_path;
    char *temp_path = NULL;
    bool archive_opened = false;

    const size_t out_path_size = strlen(path) + sizeof("/output/") + strlen(project_conf->name) + sizeof(".kiso");

    out_path = malloc(out_path_size);
    if (out_path == nullptr) {
        fprintf(stderr, "error: Failed to allocate memory for output path\n");
        goto cleanup;
    }

    snprintf(out_path, out_path_size, "%s/output/%s.kiso",
             path, project_conf->name);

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

    // Allocate the longest path to save allocation call
    // The longest path is /shaders
    const size_t temp_path_size = strlen(path) + sizeof("/shaders");
    temp_path = malloc(temp_path_size);

    if (temp_path == nullptr) {
        fprintf(stderr, "error: Failed to allocate memory for code path\n");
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
    if (project_conf->is_bytecode == true) {
        if (AddArchivePathAndProcessLua(tar, "code", temp_path, is_verbose) != 0) {
            goto cleanup;
        }
    } else {
        if (AddArchivePath(tar, "code", temp_path, is_verbose) != 0) {
            goto cleanup;
        }
    }

    KisoManifest manifest = {
        .indent = (KisoIndent) {
            .magic = KISO_MAGIC,
            .version = kKisoVersion1
        },
        .luajit_timestamp = LUAJIT_TIMESTAMP,
        .is_bytecode = project_conf->is_bytecode
    };

    strncpy(manifest.entry_point, project_conf->entry_point,
            sizeof(manifest.entry_point) - 1);
    manifest.entry_point[sizeof(manifest.entry_point) - 1] = '\0';

    LOG_VERBOSE(is_verbose,
                "Writing manifest (version=%d, luajit_timestamp=%llu, entry_point='%s')",
                manifest.indent.version,
                (unsigned long long)manifest.luajit_timestamp,
                manifest.entry_point);

    if (AddArchiveBuffer(tar, "manifest", &manifest,
                         sizeof(manifest), is_verbose) != 0) {
        goto cleanup;
    }

    // TODO: Compile shaders.

    result = 0;

cleanup:
    if (archive_opened) {
        LOG_VERBOSE(is_verbose, "Finalizing and closing archive");

        if (archive_write_close(tar) != ARCHIVE_OK) {
            fprintf(stderr, "error: Failed to finalize archive: %s\n",
                    archive_error_string(tar));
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

    free(out_path);
    return result;
}