# Export verification — Contributions-OmaLauncher (updated 2026-12-12)

Branches rebased on current upstream `main` (`f63c5322…`) and
re-attributed to the contributor account
(`Ruraam <noreply@users.noreply.github.com>`);
upstream credits untouched. Kits refreshed to match the branches.
Nothing has been pushed yet.

## Archives (current)

| Archive | Size (bytes) | SHA-256 |
|---|---|---|
| `PR-01-Pacman-Fix.zip` | 379274300 | `69ac0f51c9be6ed3238d21b20632c323d22d8cb5db6c139e9025f5eb4d9ea1a3` |
| `PR-02-Xclipse-GPU.zip` | 379527973 | `2ed187f738f512baada415dd6ec82a094d7497ef03af9a779b979dcb4ebeb1e4` |

Branch tips: PR1 `5556a0b4…`, PR2 `86790354…` (parent both `f63c5322…`).

## Checks performed on the exported copies

- Kit manifests: `sha256sum -c SHA256SUMS` clean for both kits, on
  `/sdcard` and inside both freshly extracted ZIPs (0 non-OK).
- ZIP extraction: both archives extract completely.
- Bundles: both clone directly (`HEAD` + branch ref included);
  tip commit diffs are byte-identical to the shipped `.patch` files
  (PR 2 kit patch regenerated on the new base, incl. the new
  `values-b+zh+Hant` locale strings).
- Patch application on clean base `092c7b56…` and cherry-pick onto
  current `main` `f63c5322…`: PR 1 alone OK, PR 2 alone OK,
  combined OK. Independence: PR 1 = 5 files, PR 2 = 31 files, overlap = none.
- Unit tests (isolated worktrees, targeted classes):
  PR 1 branch 10/10 PASS and PR 2 branch 25/25 PASS on the previous
  base; on the new base combined cherry-picks **39/39 PASS**
  (incl. `SharedValuesTest` 9/9).
- Anti-secret scan: no APK, `.so`, keystore/jks/p12, `local.properties`,
  private-key blocks, token patterns (`ghp_`, `github_pat_`, `AKIA…`),
  personal application id / version strings, or personal paths in the
  kits, bundles' tip trees, or either PR commit diff. Bundle history
  filename scan: only hit is upstream's own
  `patches/proot/0005-peer-credentials-across-proots.patch`.
- Licenses/provenance: Mesa patches hash to the validated pins
  (`561da398…`, `7d4b9e1b…`); JimVulkan/Mesa notices present in PR 2.
- No graphics binaries anywhere in the kits (PR 2 patch is text-only).

## Untouched

Baselines v0.1.0/v0.1.1/v0.2/v0.2.2/v0.2.3 manifest hashes unchanged
(v0.2.3: `afb89ca3…`). The owner installed `github-cli` (+ `mailcap`)
on 2026-12-12 18:10 (`pacman.log`), taking the guest from 293 to 295
packages; no package action was taken by the agent during this
preparation, and no `-Syu` was run by the agent.

## Verdicts

- **PR 1 (Pacman fix): GO** — ready to push to the fork and open.
- **PR 2 (Xclipse GPU): GO for publishing the code, conditional** —
  opt-in and safe without binaries, but **NO-GO for enabling/shipping
  the GPU path** until the maintainer chooses the asset-supply route
  and validated libraries are built and pinned. Hardware claims cover
  only the Galaxy S24+ (SM-S926B) Xclipse 940.
