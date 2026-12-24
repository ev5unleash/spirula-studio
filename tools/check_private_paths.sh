#!/bin/bash
# Fail if tracked source files contain machine-local absolute paths.
#
# This repo is public. Local dataset roots, private capture names and personal
# home directories should not be committed. Standard academic dataset names
# (Mip-NeRF 360 / 360_v2, ZipNeRF, ...) are fine -- it is the *paths* that
# leak a local layout.
#
# Usage:  bash tools/check_private_paths.sh

cd "$(dirname "$0")/.." || exit 2

# One backslash, two (a quoted string) or a forward slash.
SEP='(\\{1,2}|/)'
PATTERN="[A-Za-z]:$SEP([Uu]sers|[Cc]aptures|[Dd]atasets|[Dd]ocuments)"
PATTERN+='|/mnt/[A-Za-z0-9._-]+/|(^|[^A-Za-z0-9_])/(home/[A-Za-z0-9._-]+|root/)'
PATTERN+='|/Users/[A-Za-z][A-Za-z0-9._-]*/|/media/[a-z][a-z0-9_-]*/'

# Placeholders, and emscripten's virtual home. Removed before a line is judged.
ALLOW="[A-Za-z]:${SEP}Users$SEP(\.\.\.|<[^>]*>|%USERNAME%)"
ALLOW+='|/home/(\.\.\.|web_user([^A-Za-z0-9._-]|$))|/mnt/\.\.\./'

# Exclusions:
#   viewer/js/ssv_wasm.js  - emscripten build output (single minified line)
#   tools/check_private_paths.sh   - this file's own pattern
hits=$(git grep -nIE "$PATTERN" -- \
    ':!viewer/js/ssv_wasm.js' \
    ':!tools/check_private_paths.sh')
status=$?
if [ "$status" -gt 1 ]; then
    echo "git grep failed; nothing was checked."
    exit 2
fi
hits=$(printf '%s\n' "$hits" | LC_ALL=C sed -E "h; s#$ALLOW##g; \\#$PATTERN#!d; g") || exit 2

if [ -n "$hits" ]; then
    echo "Machine-local paths found in tracked files:"
    echo ""
    echo "$hits"
    echo ""
    echo "Replace them with a CLI argument or an environment variable."
    exit 1
fi

echo "OK: no machine-local paths in tracked files."
