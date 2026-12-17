// Copyright 2026 Podchara Phanthakhot
// SPDX-License-Identifier: Apache-2.0

#ifndef INIT_H
#define INIT_H

#include <lua.h>

#include <miniz.h>
#include <miniz_zip.h>

// Does not close the archive automatically
int RunApplication(mz_zip_archive *kaf, int argc, char *argv[]);

#endif // INIT_H
