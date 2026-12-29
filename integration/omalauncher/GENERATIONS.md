# OmaLauncher integration generations

| Generation | Repository artifact | Status |
|---|---|---|
| v0.2.4 | `omalauncher-xclipse-graphics.patch` | Exact text-only proposal for upstream PR #525. Its blob is pinned by `scripts/verify-generations.sh`; do not regenerate it from the experimental tree. |
| vc66 / experimental v0.3 | `files/` | Review snapshot only. Source lineage: vc66 `780ba030`, vc67/vc68 `95b094f5`. It is not the PR #525 patch and must not be copied into that PR. |

Kotlin tests under `files/app/src/test/` belong to experimental v0.3 and
are validated against source in the same `files/app/src/main/` tree.
CI compiles the experimental native source only. The PR #525 patch remains
byte-for-byte unchanged.
