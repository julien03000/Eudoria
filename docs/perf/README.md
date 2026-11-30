# Mesures de performances

Résultats de mesures faites sur le poste du porteur. Les fichiers bruts (CSV, JSON, captures `ProfileGPU`) restent hors
du dépôt, dans `E:\Dev\Perf` ; ici, seulement les résumés.

## Test de rendu (sous-étape 1.7)

Scène `L_RenderTest`, parcours de mesure automatique (5 points de vue + trajet), version empaquetée « Development »,
1920 × 1080, synchro verticale coupée. Méthode complète : `docs/plans/etape-01-7.md`, § 7.

Les deux campagnes doivent être **identiques** (même version de la carte, du parcours, des scripts et des niveaux de
qualité) ; seule la mémoire vive change. Toute différence de conditions (pilote graphique, version d'Unreal, Windows)
est notée dans le résultat.

| Campagne | Poste | Statut | Résultat |
|---|---|---|---|
| 1 | Ryzen 9 3900X, **16 Go** de RAM, RX 9060 XT 16 Go | ✅ Faite le 2026-11-28 | [2026-11-28-1.7-rendu-16go.md](2026-11-28-1.7-rendu-16go.md) — Haute : 116 i/s au pire, fluide |
| 2 | Même poste, **32 Go** de RAM | ⚪ À faire après le passage à 32 Go (prérequis de l'étape 3), **avec Lumen matériel** | — |

Niveaux de qualité mesurés à chaque campagne : Haute, Épique, Moyenne (2 passages chacun), Cinématique (1), après une
chauffe.

**Lumen matériel (décision du porteur, 2026-11-28)** : mesuré **avec la campagne 2**, après le passage à 32 Go.
Une seule version empaquetée, qui contient le lancer de rayons, servira aux deux séries de mesures : Lumen logiciel
(comme la campagne 1) puis Lumen matériel. Il faudra vérifier que le lancer de rayons activé dans la version ne
change pas les chiffres en Lumen logiciel (sinon, comparer la campagne 2 « logiciel » à la campagne 1 n'aurait pas
de sens) : le plus sûr est de mesurer aussi la campagne 2 « logiciel » avec la version de la campagne 1.

**Pour refaire une campagne à l'identique** (version empaquetée à jour, éditeur fermé, programmes fermés) :

```powershell
.\tools\dev\package-client.ps1
.\tools\dev\measure-render.ps1 -Tag campagne2-32go
```

Le jeu passe en plein écran 1920 × 1080 et se ferme seul (~17 min) ; tout est rangé dans `E:\Dev\Perf\<date>-<tag>`
(`summary.md` prêt à copier). Ne pas toucher le PC pendant la mesure.

## Avatars (sous-étape 2.1, phase M)

Même scène, même parcours et même outil que la 1.7, avec N avatars MetaHuman + Mutable du prototype devant la caméra,
qualité Haute seulement. Mesures faites **en l'absence du porteur** ; conclusions à tirer ensemble (ADR-0009).

| Date | Poste | Résultat |
|---|---|---|
| 2026-11-30 | 16 Go | [2026-11-30-2.1-avatars-16go.md](2026-11-30-2.1-avatars-16go.md) — S0 132 · S1 108 · S2 (5) 59 · S3 (10) 46 · S4 (20) 40 · S5 (10, LOD bas) 50 i/s au pire |
