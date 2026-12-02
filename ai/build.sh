#!/usr/bin/env bash
# Build/flash Xiaozhi + OpenCat for the DIY robot dog.
#   ./ai/build.sh                 build
#   ./ai/build.sh flash monitor   any idf.py arguments
# Needs ESP-IDF 6.1 in the environment: . ~/esp/esp-idf-v6.1/export.sh
set -euo pipefail

AI_DIR="$(cd "$(dirname "$0")" && pwd)"
XZ="$AI_DIR/xiaozhi-esp32"
PATCH="$AI_DIR/patches/xiaozhi-opencat-board.patch"

if [ -z "${IDF_PATH:-}" ]; then
  echo "ESP-IDF is not set up. Run: . ~/esp/esp-idf-v6.1/export.sh" >&2
  exit 1
fi

git -C "$AI_DIR/.." submodule update --init --depth 1 ai/xiaozhi-esp32

# Register the OpenCat board in Xiaozhi (idempotent).
if git -C "$XZ" apply --reverse --check "$PATCH" 2>/dev/null; then
  : # already applied
else
  git -C "$XZ" apply "$PATCH"
fi
ln -sfn ../../../board/opencat-s3 "$XZ/main/boards/opencat-s3"

cd "$XZ"
# IDF also picks up sdkconfig.defaults.esp32s3 automatically.
export SDKCONFIG_DEFAULTS="sdkconfig.defaults;$AI_DIR/sdkconfig.opencat"
if [ ! -f sdkconfig ]; then
  idf.py set-target esp32s3
fi
if [ $# -eq 0 ]; then
  set -- build
fi
idf.py "$@"
