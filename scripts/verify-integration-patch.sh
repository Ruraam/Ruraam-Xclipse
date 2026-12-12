#!/bin/sh
# Verify the OmaLauncher integration patch applies and reverses cleanly on the
# documented public upstream commit. Uses a throwaway worktree; the source
# clone is left untouched.
#
#   UPSTREAM_DIR  existing OmaLauncher clone (default: <repo>/work/omalauncher-upstream)
#   PIN           override the documented upstream commit (for a future rebase)
set -eu

ROOT=$(CDPATH='' cd -- "$(dirname -- "$0")/.." && pwd)
PIN=${PIN:-f63c53227095b58a3174246a8a152aa3c92a61ed}
UPSTREAM_DIR=${UPSTREAM_DIR:-"$ROOT/work/omalauncher-upstream"}
PATCH="$ROOT/integration/omalauncher/omalauncher-xclipse-graphics.patch"

if [ ! -d "$UPSTREAM_DIR/.git" ]; then
    mkdir -p "$(dirname "$UPSTREAM_DIR")"
    git clone --filter=blob:none --no-checkout https://github.com/SimonSchubert/omalauncher.git "$UPSTREAM_DIR"
fi
git -C "$UPSTREAM_DIR" fetch -q origin "$PIN" 2>/dev/null || true
git -C "$UPSTREAM_DIR" cat-file -e "$PIN^{commit}" 2>/dev/null || {
    echo "error: upstream commit $PIN is not available" >&2; exit 1; }

tmp=$(mktemp -d "${TMPDIR:-/tmp}/omalauncher-patch.XXXXXX")
trap 'git -C "$UPSTREAM_DIR" worktree remove --force "$tmp" >/dev/null 2>&1 || rm -rf "$tmp"' EXIT
git -C "$UPSTREAM_DIR" worktree add -q --detach "$tmp" "$PIN"

git -C "$tmp" apply --check "$PATCH"
git -C "$tmp" apply "$PATCH"
git -C "$tmp" apply -R --check "$PATCH"
git -C "$tmp" apply -R "$PATCH"
[ -z "$(git -C "$tmp" status --porcelain)" ] || {
    echo "error: patch reversal left changes in the worktree" >&2
    git -C "$tmp" status --short >&2
    exit 1
}

echo "verify-integration-patch: PASS on $PIN (apply + reverse)"
