# Deliberately excluded from the proposed upstream diff

These upstream-base → experimental changes exist in the Ruraam-Xclipse
experimental branch but are **not** proposed to OmaLauncher:

| Excluded change | Why |
|---|---|
| `applicationId = "dev.omalauncher.xclipseexp"` | Experimental identity; upstream keeps `dev.omalauncher` |
| `versionCode 57` / `versionName "1.19.0-ruraam-0.2.0-zink"` | Maintainer owns versioning/signing of the official APK |
| `app_name` → "Omalauncher Xclipse Exp" (`strings.xml`) | Experimental branding |
| `CHANGELOG.md` Ruraam entries | Release notes belong to the maintainer's release process |
| Blocking ghostty/proot packaging checks in `build.gradle.kts` (v0.1.1 fix: `CheckCompletePackaging`, ghostty `.source` hard-fail) | Valuable build hygiene for the experimental fork, but separate from graphics support; the Xclipse manifest check inside it can be re-proposed separately |
| Binary `.so` assets (`assets/xclipse/libvulkan_radeon.so`, `assets/xclipse-zink/*.so*`, ~41 MB) | No binaries in the patch; maintainer rebuilds/supplies them. Each build writes its own `SHA256SUMS`; the app reads the RADV one from `assets/xclipse/SHA256SUMS`. `runtime/validated-artifacts.sha256` keeps the historical v0.2 references only |
| Personal theme, `Android Time`, home layout/widgets, Linux environment customisations | Personal material, never part of a graphics PR |
| Signing material, keystores, `local.properties` | Secrets; the official signature stays with the maintainer |

Everything else in `omalauncher-xclipse-graphics.patch` is graphics-only:
detection, deployment, ICD/Zink per-process selection, settings toggle,
Mali/Adreno-preserving precedence, and unit tests.
