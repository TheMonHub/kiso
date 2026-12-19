// Copyright 2026 Podchara Phanthakhot
// SPDX-License-Identifier: Apache-2.0

#if defined(_WIN32)
#include <fcntl.h>
#else
// NOLINTNEXTLINE(bugprone-reserved-identifier,cert-dcl37-c,cert-dcl51-cpp)
#define _GNU_SOURCE
#include <unistd.h>
#endif

#include "kiso/osal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef __GLIBC__
#define secure_getenv(name) getenv(name)
#endif

typedef struct TempFile {
    char *path;
    FILE *file;
} TempFile;

static TempFile *g_temp_lib_files = nullptr;
static size_t g_temp_lib_count = 0;
static size_t g_temp_lib_capacity = 0;

static int TrackTempLib(FILE *file, const char *path) {
    if (g_temp_lib_count == g_temp_lib_capacity) {
        const size_t new_capacity = g_temp_lib_capacity ? g_temp_lib_capacity * 2 : 4;
        TempFile *new_files = realloc(g_temp_lib_files, new_capacity * sizeof(TempFile));
        if (!new_files) {
            return 1;
        }
        g_temp_lib_files = new_files;
        g_temp_lib_capacity = new_capacity;
    }
    char *path_copy = strdup(path);
    if (!path_copy) {
        return 1;
    }
    g_temp_lib_files[g_temp_lib_count].path = path_copy;
    g_temp_lib_files[g_temp_lib_count].file = file;
    g_temp_lib_count++;
    return 0;
}

FILE *CreateTempSharedLib(char *out_path, size_t path_size) {
#ifdef _WIN32
    char temp_dir[MAX_PATH];
    if (GetTempPathA(MAX_PATH, temp_dir) == 0) {
        return nullptr;
    }

    const int written = snprintf(out_path, path_size, "%skiso_lib_%lu_%llu.dll", temp_dir, GetCurrentProcessId(), GetTickCount64());
    if (written < 0 || (size_t)written >= path_size) {
        return nullptr;
    }

    const HANDLE hFile = CreateFileA(
        out_path,
        GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        nullptr,
        CREATE_NEW,
        FILE_ATTRIBUTE_TEMPORARY,
        nullptr
    );

    if (hFile == INVALID_HANDLE_VALUE) {
        return nullptr;
    }

    const int fd = _open_osfhandle((intptr_t)hFile, _O_BINARY | _O_RDWR);
    if (fd == -1) {
        CloseHandle(hFile);
        remove(out_path);
        return nullptr;
    }
    FILE *fp = _fdopen(fd, "w+b");
    if (!fp) {
        _close(fd);
        remove(out_path);
        return nullptr;
    }

    if (TrackTempLib(fp, out_path)) {
        fclose(fp);
        remove(out_path);
        return nullptr;
    }

    return fp;
#else
    const char *tmp_dir = secure_getenv("TMPDIR");
    if (!tmp_dir || tmp_dir[0] == '\0') {
        tmp_dir = P_tmpdir;
    }

    const int written = snprintf(out_path, path_size, "%s/kiso_lib_XXXXXX", tmp_dir);
    if (written < 0 || (size_t)written >= path_size) {
        return nullptr;
    }

    const int fd = mkstemp(out_path);
    if (fd == -1) {
        return nullptr;
    }

    if (fchmod(fd, S_IRWXU) == -1) {
        close(fd);
        remove(out_path);
        return nullptr;
    }

    FILE *fp = fdopen(fd, "w+b");
    if (!fp) {
        close(fd);
        remove(out_path);
        return nullptr;
    }

    if (TrackTempLib(fp, out_path)) {
        fclose(fp);
        remove(out_path);
        return nullptr;
    }
    return fp;
#endif
}

void CleanupTempSharedLibs(void) {
    for (size_t i = 0; i < g_temp_lib_count; i++) {
        fclose(g_temp_lib_files[i].file);
        if (remove(g_temp_lib_files[i].path) != 0) {
            perror("remove");
        }
        free(g_temp_lib_files[i].path);
    }

    free(g_temp_lib_files);

    g_temp_lib_files = nullptr;
    g_temp_lib_count = 0;
    g_temp_lib_capacity = 0;
}