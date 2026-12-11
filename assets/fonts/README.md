# Polices de l'interface (V2.5)

| Fichier | Source | Licence |
|---|---|---|
| `IBMPlexSans-Regular.ttf`, `IBMPlexSans-Medium.ttf` | github.com/IBM/plex, release `@ibm/plex-sans@1.3.6` | SIL OFL 1.1 (`OFL-IBMPlex.txt`) |
| `IBMPlexMono-Regular.ttf` | github.com/IBM/plex, release `@ibm/plex-mono@2.5.0` | SIL OFL 1.1 (`OFL-IBMPlex.txt`) |
| `lucide.ttf`, `lucide-codepoints.json` | github.com/lucide-icons/lucide, release `1.90.0` (lucide-font) | ISC (`LICENSE-Lucide.txt`) |

Téléchargées le 2026-12-11 avec l'accord de l'utilisateur ; seuls les fichiers utiles ont été gardés (les archives font 23 Mo).

## Couverture des glyphes (vérifiée sur la table `cmap`)
Glyphes visés par le brief : `θ ω λ μ ρ σ Ω Δ Φ ε ² ³ √ ≈ ± · × → ∞ ⊥ °`.
- **Plex Sans Regular** : tous, **sauf `⊥` (U+22A5)**.
- **Plex Mono Regular** : **aucune lettre grecque** (θ ω λ μ ρ σ Ω Δ Φ ε) ni `⊥`. Les valeurs et unités en Mono qui contiennent du grec doivent retomber sur Plex Sans (fusion `MergeMode`) ou sur Segoe UI.
