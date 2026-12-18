#!/bin/sh
set -eu
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
local_env="$project_dir/../../work/wii-toolchain/env.sh"
if [ -f "$local_env" ]; then
    . "$local_env"
else
    : "${DEVKITPRO:?Installer devkitPro Wii ou définir DEVKITPRO}"
    export DEVKITPPC="${DEVKITPPC:-$DEVKITPRO/devkitPPC}"
fi
exec make -C "$project_dir/wii" "$@"
