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

#include <string.h>

#ifndef __GLIBC__
#define secure_getenv(name) getenv(name)
#endif

// Windows: Nothing needed to be done. (I hope Windows close the file handle on program exit automatically....)
// POSIX: Uses unlink() to remove the file after use.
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
        FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE,
        nullptr
    );

    if (hFile == INVALID_HANDLE_VALUE) {
        return nullptr;
    }

    const int fd = _open_osfhandle((intptr_t)hFile, _O_BINARY | _O_RDWR);
    if (fd == -1) {
        CloseHandle(hFile);
        return nullptr;
    }
    FILE *fp = _fdopen(fd, "w+b");
    if (!fp) {
        _close(fd);
        return nullptr;
    }
    return fp;
#else
    const char *tmp_dir = secure_getenv("TMPDIR");
    if (!tmp_dir || tmp_dir[0] == '\0') {
        tmp_dir = P_tmpdir;
    }

#ifdef __APPLE__
    const char *ext = ".dylib";
#else
    const char *ext = ".so";
#endif

    const int written = snprintf(out_path, path_size, "%s/kiso_lib_XXXXXX%s", tmp_dir, ext);
    if (written < 0 || (size_t)written >= path_size) {
        return nullptr;
    }

    const int fd = mkstemps(out_path, (int)strlen(ext));
    if (fd == -1) {
        return nullptr;
    }

    if (fchmod(fd, S_IRWXU) == -1) {
        close(fd);
        unlink(out_path);
        return nullptr;
    }

    FILE *fp = fdopen(fd, "w+b");
    if (!fp) {
        close(fd);
        unlink(out_path);
        return nullptr;
    }
    return fp;
#endif
}

#ifndef _WIN32
void FinalizeTempSharedLib(const char *path) {
    if (path && path[0] != '\0') {
        unlink(path);
    }
}
#endif
