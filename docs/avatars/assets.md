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
| `unreal/Scripts/retouch_avatar_content.py` | les **retouches** d'Eudoria sur ces fichiers (§ 3 bis), lancées par le script de mise en place |
| `tools/avatars/retouched-content.sha1.json` | l'empreinte SHA-1 des fichiers **une fois retouchés** (2 fichiers) |
| `tools/dev/setup-avatars.ps1` | copie, retouches, vérification, remise en état |
| `tools/avatars/test-setup-avatars.ps1` | test du script sur un faux exemple et une fausse retouche (quelques secondes, sans Unreal) |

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
.\tools\dev\setup-avatars.ps1          # remet ce qui manque ou a changé, refait les retouches ; ne fait rien si tout est en place
.\tools\dev\setup-avatars.ps1 -Check   # vérifie seulement (code de sortie 1 s'il y a un écart)
```
L'éditeur doit être **fermé** quand une retouche est nécessaire (le script lance l'éditeur sans fenêtre, ~30 s).

Un exemple qui ne correspond plus aux empreintes (exemple modifié, **autre version d'Epic** après une mise à jour du
moteur) est **refusé** : on refait la liste (`list_avatar_dependencies.py`), on la compare, puis on réécrit les empreintes
avec `-WriteManifest`, en le notant dans `docs/PROGRESS.md`.

## 3 bis. Retouches (décision D3 du plan 2.3)

Les fichiers d'Epic ne sont **jamais** retouchés à la main : `unreal/Scripts/retouch_avatar_content.py` le fait, et
`setup-avatars.ps1` le lance dès qu'un fichier à retoucher n'est pas dans son état retouché. Retouches actuelles :

| Fichier | Retouche | Pourquoi |
|---|---|---|
| `MetaHumans/Head/MH_Female_Groom_Afro/Hair_L_AfroCurly` | solveur des cheveux « Cosserat Rods » → **« Angular Springs »** (les 4 autres « grooms » l'ont déjà : tresses, sourcils, cils, duvet ; test Unreal `Eudoria.Editor.GroomSolvers`) | l'afro d'Epic « explose » en 5.8 (ADR-0009, C7) |
| `MetaHumans/Common/…/Body/metahuman_base_skel` | squelette du corps **compatible** avec celui du mannequin ; maillage d'aperçu **fixé au corps** | jouer les animations de la 1.7 ; sans aperçu fixé, le moteur en prend un au hasard et le fichier enregistré change d'une fois sur l'autre |

Une retouche donne **toujours les mêmes octets** (vérifié 3 fois en repartant de l'original) : leurs empreintes sont
dans `retouched-content.sha1.json`, et `-Check` les vérifie. Après un changement du script de retouche (ou du moteur),
on réenregistre ces empreintes :

```powershell
.\tools\dev\setup-avatars.ps1 -WriteRetouchManifest   # remet les originaux, retouche, enregistre le résultat
```

Les 3 Animation Blueprints / Control Rig d'Epic nécessaires ne sont **pas** retouchés : ils sont acceptés tels quels par
la règle R1 (liste blanche `unreal/Config/EudoriaBlueprintWhitelist.txt`, ADR-0010).

## 3 ter. Atelier des visages (hors dépôt, plan 2.3)

Les 29 visages d'Epic sont **fabriqués sur ce PC** avec MetaHuman Creator (rig et textures par le service en ligne
d'Epic : le **porteur** est connecté à son compte Epic, il tape lui-même ses identifiants). Tout ce que l'atelier produit
va dans `unreal/Content/AvatarFaces/` (**ignoré par git**, ~0,5 Go par visage) ; le jeu n'y fait jamais référence. Les
analyses du projet (règle R1, coiffures) **sautent ce dossier** : la fabrication y copie des Control Rigs d'Epic.

| Script | Rôle | Lancement |
|---|---|---|
| `unreal/Scripts/build_faces.py` | copie un préréglage, rig « joints only », textures 2K, assemblage → `AvatarFaces/Built/<Nom>` | éditeur **complet**, par lots (`EUDORIA_FACES=Ada,Aera`) |
| `unreal/Scripts/make_identity_morphs.py` | morphoses d'identité **sans le cou** `ID_<Nom>` sur une **copie** de la tête d'Epic (`AvatarFaces/Morphs/SKM_FaceIdentity`) ; mesure le cou sur le fichier enregistré | éditeur en ligne de commande |
| `unreal/Scripts/capture_avatar_boards.py` | captures : visages (fabriqué / morphose / mélanges) ou corps entiers | éditeur complet (partie jouée dans l'éditeur) |
| `unreal/Scripts/measure_bodies.py` | taille, épaules, hanches de chaque corps, et écart au corps féminin des vêtements | éditeur en ligne de commande |
| `tools/avatars/compose-board.ps1` | assemble les captures en une planche annotée (JPEG) | PowerShell |

Un visage déjà fabriqué est sauté (relancer ne change rien) ; pour le refaire, supprimer ses dossiers
`AvatarFaces/Built/<Nom>` et `AvatarFaces/Characters/MHC_<Nom>`.

## 4. Plugins

Activés dans `unreal/Eudoria.uproject` (point de contrôle 1 du plan 2.3, § 9.4) : Mutable, HairStrands,
HairStrandsMutable, RigLogic, FullBodyIK ; **réservés à l'éditeur** (`TargetAllowList: Editor`, jamais dans le client) :
MetaHumanCharacter (fabrication des visages et du corps masculin) et GeometryScripting (calcul des morphoses).
