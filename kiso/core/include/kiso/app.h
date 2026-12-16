// Copyright 2026 Podchara Phanthakhot
// SPDX-License-Identifier: Apache-2.0

#ifndef INIT_H
#define INIT_H

#include <lua.h>

#include <miniz.h>
#include <miniz_zip.h>

void HandleLuaError(lua_State *state);
void HandlePossibleExitRequest(lua_State *state);
void RunUpdate(lua_State *state, double deltaTime, const char *callbackName);

bool ShouldExit();
int GetCurrentExitCode();
double GetLimitCallbacksRate();
// Does not close the archive automatically
int RunApplication(mz_zip_archive *kaf, int argc, char *argv[]);

#endif // INIT_H
