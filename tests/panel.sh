#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -f "$tmp/test"; rmdir "$tmp"' EXIT
for source in '' -DPC_RGB565; do
    for path in '' -DPC_FORCE_NV21; do
        ${CC:-cc} -std=c11 -Iinclude -Wall -Wextra -Werror -Wno-unused-function \
            $source $path tests/panel.c -o "$tmp/test"
        "$tmp/test"
    done
done
