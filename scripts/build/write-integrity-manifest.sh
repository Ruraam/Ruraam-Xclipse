#!/bin/sh
# Write a `sha256sum`-format integrity manifest for one built artifact.
# Usage: write-integrity-manifest.sh <file> [output] [manifest-name]
# Defaults: output = <file>.sha256, name = basename of <file>.
set -eu

[ $# -ge 1 ] || { echo "usage: $0 <file> [output] [manifest-name]" >&2; exit 2; }
src=$1
out=${2:-"$src.sha256"}
name=${3:-$(basename "$src")}

[ -f "$src" ] || { echo "error: $src not found" >&2; exit 1; }
hash=$(sha256sum "$src" | awk '{print $1}')
printf '%s  %s\n' "$hash" "$name" > "$out"
echo "wrote $out"
cat "$out"
