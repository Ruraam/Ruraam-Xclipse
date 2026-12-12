#!/bin/sh
# Anti-secret scan for this repository (run before committing/pushing).
# Checks: secret-shaped filenames, PEM private-key blocks, common token
# shapes, and hard-coded private workspace/Android paths in authored files.
# Exits non-zero on any hit. Excludes .git and this script itself.
set -eu

ROOT=$(CDPATH='' cd -- "$(dirname -- "$0")/.." && pwd)
cd "$ROOT"
fail=0
bad() { echo "FAIL: $*"; fail=1; }

# 1) Secret-shaped file names (anywhere in the tree)
hits=$(find . -path ./.git -prune -o -type f \( \
    -name '*.keystore' -o -name '*.jks' -o -name '*.p12' \
    -o -name 'keystore.properties' -o -name 'id_rsa*' -o -name 'id_ed25519*' \
    -o -name 'auth.json' -o -name 'local.properties' \) -print)
[ -z "$hits" ] || bad "secret-named files: $hits"

# 2) Content patterns (text files, this script excluded)
patterns='BEGIN [A-Z ]*PRIVATE KEY|ghp_[A-Za-z0-9]{20,}|github_pat_[A-Za-z0-9_]{20,}|AKIA[0-9A-Z]{16}|xox[baprs]-[A-Za-z0-9-]+|Bearer [A-Za-z0-9._-]{20,}'
if grep -rInE "$patterns" --exclude-dir=.git --exclude='scan-secrets.sh' . >/dev/null 2>&1; then
    bad "token/private-key shaped content found:"
    grep -rInE "$patterns" --exclude-dir=.git --exclude='scan-secrets.sh' . | head -n 20 || true
fi

# 3) Personal paths that must not leak into authored files
paths='/root/Ruraam-Xclipse|/root/\.cache|/sdcard/Download/Ruraam|Ruraam-Xclipse-dev'
if grep -rInE "$paths" --exclude-dir=.git --exclude='scan-secrets.sh' --exclude-dir=work . >/dev/null 2>&1; then
    bad "personal absolute paths found:"
    grep -rInE "$paths" --exclude-dir=.git --exclude='scan-secrets.sh' --exclude-dir=work . | head -n 20 || true
fi

# 4) Same checks over every reachable commit, not only the working tree.
if git rev-parse --git-dir >/dev/null 2>&1 && [ -n "$(git rev-list --all 2>/dev/null | head -n 1)" ]; then
    # shellcheck disable=SC2046  # commit list is whitespace-safe
    if git grep -InE "$patterns" $(git rev-list --all) -- . ':(exclude)scripts/scan-secrets.sh' >/dev/null 2>&1; then
        bad "token/private-key shaped content in history:"
        # shellcheck disable=SC2046
        git grep -InE "$patterns" $(git rev-list --all) -- . ':(exclude)scripts/scan-secrets.sh' | head -n 20 || true
    fi
    if git log --all --format=%B | grep -InE "$patterns|$paths" >/dev/null 2>&1; then
        bad "secret-shaped content or personal paths in commit messages:"
        git log --all --format=%B | grep -InE "$patterns|$paths" | head -n 20 || true
    fi
    # shellcheck disable=SC2046
    if git grep -InE "$paths" $(git rev-list --all) -- . ':(exclude)scripts/scan-secrets.sh' >/dev/null 2>&1; then
        bad "personal absolute paths in history:"
        # shellcheck disable=SC2046
        git grep -InE "$paths" $(git rev-list --all) -- . ':(exclude)scripts/scan-secrets.sh' | head -n 20 || true
    fi
fi

if [ "$fail" = 0 ]; then
    echo "scan-secrets: clean"
else
    echo "scan-secrets: FAIL" >&2
    exit 1
fi
