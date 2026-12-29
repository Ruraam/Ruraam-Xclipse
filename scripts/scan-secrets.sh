#!/bin/sh
# Anti-secret scan for this repository (run before committing/pushing).
# Checks the current working tree only: secret-shaped filenames, PEM private-key
# blocks, common token shapes, and hard-coded private workspace/Android paths.
# Deliberate scope limit (Rom decision, 2026-12-29): old local paths remain in
# reachable Git history. History is not rewritten; no secret is involved.
# No project-file allowlist or per-file exception. This scanner excludes only
# its own source from content matching because it contains the literal patterns.
# Excludes .git metadata. Exits non-zero on any hit in the current tree.
set -eu

ROOT=$(CDPATH='' cd -- "$(dirname -- "$0")/.." && pwd)
cd "$ROOT"
fail=0
bad() { echo "FAIL: $*"; fail=1; }

# 1) Secret-shaped file names (anywhere in the current tree)
hits=$(find . -path ./.git -prune -o -type f \( \
    -name '*.keystore' -o -name '*.jks' -o -name '*.p12' \
    -o -name 'keystore.properties' -o -name 'id_rsa*' -o -name 'id_ed25519*' \
    -o -name 'auth.json' -o -name 'local.properties' \) -print)
[ -z "$hits" ] || bad "secret-named files: $hits"

# 2) Content patterns (current tree text files; scanner source excluded)
patterns='BEGIN [A-Z ]*PRIVATE KEY|ghp_[A-Za-z0-9]{20,}|github_pat_[A-Za-z0-9_]{20,}|AKIA[0-9A-Z]{16}|xox[baprs]-[A-Za-z0-9-]+|Bearer [A-Za-z0-9._-]{20,}'
if grep -rInE "$patterns" --exclude-dir=.git --exclude='scan-secrets.sh' . >/dev/null 2>&1; then
    bad "token/private-key shaped content found:"
    grep -rInE "$patterns" --exclude-dir=.git --exclude='scan-secrets.sh' . | head -n 20 || true
fi

# 3) Personal paths that must not leak into current authored files.
# Motifs intentionally unchanged; only the current working tree is scanned.
paths='/root/Ruraam-Xclipse|/root/\.cache|/sdcard/Download/Ruraam|Ruraam-Xclipse-dev'
if grep -rInE "$paths" --exclude-dir=.git --exclude='scan-secrets.sh' . >/dev/null 2>&1; then
    bad "personal absolute paths found in current tree:"
    grep -rInE "$paths" --exclude-dir=.git --exclude='scan-secrets.sh' . | head -n 20 || true
fi

if [ "$fail" = 0 ]; then
    echo "scan-secrets: clean (working tree only; Git history intentionally not scanned)"
else
    echo "scan-secrets: FAIL" >&2
    exit 1
fi
