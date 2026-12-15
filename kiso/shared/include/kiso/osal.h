// Copyright 2026 Podchara Phanthakhot
// SPDX-License-Identifier: Apache-2.0

#ifndef OSAL_H
#define OSAL_H

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

#ifdef _WIN32

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <windows.h>
#include <direct.h>

#define CREATE_DIR(path) (_mkdir(path) == 0)

#define getcwd _getcwd
#define chdir _chdir
#define KISO_PATH_MAX _MAX_PATH

#else

#include <sys/stat.h>
#include <unistd.h>
#include <limits.h>

#define KISO_PATH_MAX PATH_MAX

#define CREATE_DIR(path) (mkdir(path, 0700) == 0)

#endif

typedef enum {
    kPathNotFound,
    kPathError,
    kPathDirectory,
    kPathFile,
    kPathOther
} KisoPathType;

static KisoPathType GetPathType(const char *path) {
#ifdef _WIN32
    const DWORD attrs = GetFileAttributesA(path);
    if (attrs == INVALID_FILE_ATTRIBUTES) {
        const DWORD err = GetLastError();
        if (err == ERROR_FILE_NOT_FOUND || err == ERROR_PATH_NOT_FOUND) {
            return kPathNotFound;
        }
        return kPathError;
    }
    if (attrs & FILE_ATTRIBUTE_REPARSE_POINT) {
        return kPathOther;
    }
    if (attrs & FILE_ATTRIBUTE_DIRECTORY) {
        return kPathDirectory;
    }
    return kPathFile;
#else
    struct stat st;
    if (lstat(path, &st) != 0) {
        return (errno == ENOENT) ? kPathNotFound : kPathError;
    }
    if (S_ISDIR(st.st_mode)) {
        return kPathDirectory;
    }
    if (S_ISREG(st.st_mode)) {
        return kPathFile;
    }
    return kPathOther;
#endif
}

FILE *CreateTempSharedLib(char *out_path, size_t path_size);
void CleanupTempSharedLibs();

#endif // OSAL_H