#!/bin/bash
# Author  : Sylvain Deguire (VA2OPS)
# Date    : August 2026
# Purpose : Build QtScanner out-of-source (matches QtPatWinlink layout).

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$SCRIPT_DIR/../QtScanner-build"

mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

qmake6 "$SCRIPT_DIR/QtScanner.pro"
make -j$(nproc)

echo "Binary: $BUILD_DIR/QtScanner"
