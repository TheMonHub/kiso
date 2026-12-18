#!/bin/bash

#
# Copyright 2026 Podchara Phanthakhot
# SPDX-License-Identifier: Apache-2.0
#

set -euo pipefail

if [[ $EUID -ne 0 && -z "${TERMUX_VERSION:-}" ]]; then
    SUDO="sudo"
else
    SUDO=""
fi

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" &>/dev/null && pwd)"
BUILD_DIR="${SCRIPT_DIR}/build"

cmake -S "${SCRIPT_DIR}" -B "${BUILD_DIR}"
cmake --build "$BUILD_DIR"
$SUDO cmake --install "$BUILD_DIR"
