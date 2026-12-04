# Contenu d'Epic pour l'avatar (sous-étape 2.3)

Ce contenu **n'est pas dans le dépôt** (ADR-0009) : il vient de l'exemple **« Mutable Sample »** d'Epic (Fab, licence
standard de Fab : partage des fichiers seuls interdit, sauf avec des collaborateurs du projet ; plan 2.3 § 3 ter).
Cette page est la **recette** pour le retrouver ; `tools/dev/setup-avatars.ps1` le met en place ou dit exactement ce qui
ne va pas.

| Fichier | Rôle |
|---|---|
| `tools/avatars/required-content.txt` | la liste exacte des **356 paquets** nécessaires (629 Mo) |
| `unreal/Scripts/list_avatar_dependencies.py` | le script de l'éditeur qui produit cette liste (dépendances de l'objet Mutable) |
| `tools/avatars/required-content.sha1.json` | l'empreinte SHA-1 de chaque fichier de l'exemple **intact** (écrite une fois, voir § 2) |
| `tools/dev/setup-avatars.ps1` | copie, vérification, remise en état |
| `tools/avatars/test-setup-avatars.ps1` | test du script sur un faux exemple (quelques secondes, sans contenu d'Epic) |

## 1. La copie intacte de l'exemple (porteur)

Le porteur crée, depuis le **lanceur Epic** (connexion à son compte), un projet **« Mutable Sample »** pour Unreal
Engine 5.8 dans **`E:\Dev\Sources\MutableSample`** (~8 Go). **On n'y touche jamais** : ni ouverture pour le modifier, ni
enregistrement. C'est la référence : les retouches d'Eudoria (morphoses, solveurs de cheveux, squelettes) sont refaites
par script, **dans le projet Eudoria**, après la copie (plan 2.3, décision D3).

Le prototype `E:\Dev\Proto\AvatarEval` ne convient **pas** comme source : ses fichiers d'Epic ont été retouchés
pendant l'évaluation (2.1).

## 2. Première mise en place (une seule fois)

```powershell
.\tools\dev\setup-avatars.ps1 -WriteManifest   # enregistre les empreintes de l'exemple intact
.\tools\dev\setup-avatars.ps1                  # copie les 356 paquets dans unreal/Content (/Game/MetaHumans/…, /Game/Showcase/…)
```

Les fichiers gardent **les mêmes chemins** que dans l'exemple (`/Game/MetaHumans/…`), pour que leurs références internes
restent valides. Les dossiers `unreal/Content/MetaHumans/` et `unreal/Content/Showcase/` sont ignorés par git.

## 3. Ensuite

```powershell
.\tools\dev\setup-avatars.ps1          # remet ce qui manque ou a changé ; ne fait rien si tout est en place
.\tools\dev\setup-avatars.ps1 -Check   # vérifie seulement (code de sortie 1 s'il y a un écart)
```

Un exemple qui ne correspond plus aux empreintes (exemple modifié, **autre version d'Epic** après une mise à jour du
moteur) est **refusé** : on refait la liste (`list_avatar_dependencies.py`), on la compare, puis on réécrit les empreintes
avec `-WriteManifest`, en le notant dans `docs/PROGRESS.md`.

## 4. Plugins

Activés dans `unreal/Eudoria.uproject` (point de contrôle 1 du plan 2.3, § 9.4) : Mutable, HairStrands,
HairStrandsMutable, RigLogic, FullBodyIK ; **réservés à l'éditeur** (`TargetAllowList: Editor`, jamais dans le client) :
MetaHumanCharacter (fabrication des visages et du corps masculin) et GeometryScripting (calcul des morphoses).
