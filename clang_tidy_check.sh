#!/bin/bash

#
# Copyright 2026 Podchara Phanthakhot
# SPDX-License-Identifier: Apache-2.0
#

set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" &>/dev/null && pwd)"
BUILD_DIR="${SCRIPT_DIR}/clang-tidy-build"

cmake -S "${SCRIPT_DIR}" -B "${BUILD_DIR}" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build "$BUILD_DIR" --target KisoRuntimeEmbed KisoEmbed
run-clang-tidy -p "${BUILD_DIR}" -j "$(nproc)" "^${SCRIPT_DIR}/kiso/.*"
