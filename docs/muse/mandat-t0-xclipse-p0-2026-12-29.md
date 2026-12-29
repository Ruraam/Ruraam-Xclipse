# Mandat T0 Ruraam-Xclipse P0 (GO Rom 2026-12-29 19:16)

Contexte : étude APKarchy docs/audits-muse@4e58902, tranches T0-T4.
Audit 2026-12-27 : NO-GO v0.3 reconstructible (docs/audits-muse@a466895).
Sources récupérées : vc66 780ba030, vc67/vc68 95b094f5,
preuves recovery/exports-20261227@7a1b9df, main intacte.

## Périmètre P0 uniquement
1. Corriger le débordement de tas xclipseprobe.c, preuve par test.
2. Générations cohérentes : une seule source de vérité version.
3. Assets publiés défectueux : régénérer ou retirer, SHA vérifiés.
4. Staging atomique : pas d'état intermédiaire visible.
5. CI : compilation native réelle, échec si elle casse.
6. Reconstructible de zéro depuis le dépôt, procédure écrite.
Interdits : pas de vc66 dans PR OmaLauncher #525, pas de branchement
APKarchy, pas de release, pas de fusion main sans GO distinct.
Rapport : commits, CI, preuves, limitations honnêtes.
