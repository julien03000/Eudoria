# Étape 1.7 — Test de rendu : scène après connexion, Lumen + Nanite, mesures sur le poste

> Statut : **✅ plan validé par le porteur le 2026-11-27** (D1 à D8 = recommandations, avec les deux compléments du
> § 11.1). Partie A en cours.

## 1. Vérifications faites avant d'écrire ce plan (2026-11-27)

| Point | Constat |
|---|---|
| Plugin Fab | Le lanceur l'enregistre (« Fab UE Plugin », `FabPlugin_5.8`, 109 Mo) dans **`C:\Program Files\Epic Games\UE_5.8`, dossier inexistant**. Aucun dossier `Fab` dans `E:\Epic Games\UE_5.8\Engine\Plugins` → **le plugin n'est pas réellement installé**. |
| Bug connu Fab + 5.8.4 | Rapport sur le forum d'Epic (29/10/2026, sans réponse) : avec **Fab 0.0.22** installé sur **UE 5.8.4 du lanceur**, la compilation d'un projet **C++** échoue avant notre code (`RulesError` : type `FabToolset` introuvable). Désinstaller Fab → la compilation repasse. **C'est notre cas exact** (projet C++, `Build.bat`) → risque n° 1 du plan (§ 4.3). |
| Cache de Fab | Par défaut `%LOCALAPPDATA%\Temp\FabLibrary` (sur C:, celui qu'on a supprimé le 2026-11-24, 6,1 Go). Réglage annoncé par des utilisateurs : commande `Fab.ShowSettings` dans l'éditeur (chemin du cache) ; **non confirmé par Epic**, à vérifier sur le plugin réel. |
| Cache du lanceur (« Vault ») | `C:\ProgramData\Epic\EpicGamesLauncher\VaultCache` : vide (0 Mo). |
| Megascans | Selon deux articles (5 et 13/11/2026), **toute la bibliothèque Megascans est redevenue gratuite sur Fab** depuis le 05/11/2026, sous la **licence standard de Fab** (usage commercial permis ; **redistribution des fichiers seuls interdite**, dépôt public interdit ; dépôt privé : non traité). Sources secondaires : **la ligne « licence » de chaque fiche sera vérifiée** avant tout ajout (§ 5.2). |
| Personnage | Le moteur fournit le mannequin (Manny/Quinn) dans `Templates\TemplateResources\High\Characters` (**125 Mo**, 128 fichiers) : maillage, matériaux, animations, et un espace de mélange **`BS_Idle_Walk_Run`**. Il contient aussi **`ABP_Unarmed`** (Animation Blueprint) et des **Control Rig** : ce sont des Blueprints **avec logique**, que notre test `Eudoria.Editor.NoBlueprintLogic` refuserait (il scanne tout `/Game`). |
| Carte graphique | **AMD Radeon RX 9060 XT, 16 Go** de mémoire vidéo (lu dans le registre), pilote du 18/11/2026. Écran **1920 × 1080 à 240 Hz**. |
| Disques | C: **66,7 Go** libres ; E: **833 Go** libres. |
| Projet | DirectX 12, SM6, ombres virtuelles activées, éclairage statique désactivé ; Lumen **non écrit explicitement** dans `DefaultEngine.ini`. Carte actuelle : `/Engine/Maps/Entry` (vide). La session (`UEudoriaSessionSubsystem`) est un sous-système de `GameInstance` → **elle survit au changement de carte**. |
| Outils de mesure | Unreal Insights présent (`Engine\Binaries\Win64\UnrealInsights.exe`). |

## 2. Objectif et résultat visible

Après « Bienvenue, <pseudo> », un bouton **« Entrer dans la scène de test »** charge une petite scène photoréaliste
(une clairière rocheuse d'environ 100 m × 100 m, éclairage de jour, Lumen + Nanite). Le joueur y marche et court à la
troisième personne. Une **mesure automatique** (une touche) parcourt des points de vue fixes à plusieurs niveaux de
qualité et écrit les résultats ; ils sont recopiés dans `docs/perf/`. Conclusion : **l'ADR-0003 (Unreal) est-il validé
sur ton poste ?**

Ce que la 1.7 **ne fait pas** : pas de serveur de monde, pas de ticket d'entrée (la scène est locale, l'étape 3 s'en
chargera), pas de multijoueur, pas d'avatar personnalisé (étape 2), pas de VR/mobile (fin d'étape 4).

## 3. Découpage proposé (une tâche à la fois)

- **Partie A — Préparatifs** : plugin Fab réinstallé sur E: **et compilation vérifiée**, cache sur E:, liste des assets
  (licence, taille) **validée par toi**, contenu en place hors du dépôt. → **point de contrôle avec toi.**
- **Partie B — La scène et le personnage** (C++ + script Python de construction de la carte) + tests.
- **Partie C — Mesures** : outil de mesure, version empaquetée, campagne de mesures, `docs/perf/`, conclusion ADR-0003.

## 4. Plugin Fab : réinstallation sur E: et cache sur E: (point 1)

### 4.1 Réinstallation
Le lanceur croit le plugin installé dans un dossier qui n'existe pas. Procédure (à la main, § 10, M1) :
1. Lanceur → Bibliothèque → carte « 5.8 » → **Plugins installés** : retirer « Fab » s'il y figure.
2. Réinstaller le plugin Fab (« Installer sur le moteur » → 5.8). Le lanceur connaît désormais le moteur sur E:
   (`LauncherInstalled.dat` le confirme) → destination attendue `E:\Epic Games\UE_5.8\Engine\Plugins\Fab`.
3. Je vérifie : dossier présent, version du plugin (`Fab.uplugin`), manifeste du lanceur pointant vers E:.
4. *Si le lanceur refuse* (il croit le plugin déjà là) : je te proposerai de **renommer** (pas supprimer) le manifeste
   périmé `FabPlugin_5.8` dans `C:\ProgramData\Epic\EpicGamesLauncher\Data\Manifests`, lanceur fermé, avec ton accord.

### 4.2 Cache sur E:
- Dans l'éditeur : `Fab.ShowSettings` → chemin du cache = **`E:\Dev\FabCache`** (et chemin de bibliothèque s'il existe).
  Si ce réglage est stocké dans un `.ini` de l'utilisateur, je le lirai pour le documenter dans `docs/SETUP.md`.
- Lanceur → Paramètres → **emplacement du cache « Vault »** → `E:\Dev\EpicVaultCache` (s'il existe encore).
- **Preuve** : après le premier téléchargement, `%LOCALAPPDATA%\Temp\FabLibrary` ne doit pas exister ou rester vide,
  et `E:\Dev\FabCache` doit avoir grossi. Si le réglage ne marche pas (des utilisateurs le signalent) : on **vide le
  cache après chaque import** (ce n'est qu'une copie du téléchargement ; l'asset vit ensuite dans le projet).
- Je ne propose **pas** de déplacer la variable `TEMP` de Windows (effet sur tous les programmes).

### 4.3 Risque : le bug `FabToolset` (compilation C++ cassée)
Juste après l'installation, **avant tout le reste**, je relance `tools/dev/build-unreal.ps1` :
- **compile** → on continue avec le plugin dans le projet Eudoria ;
- **échoue** comme sur le forum → j'essaie `{"Name": "Fab", "Enabled": false}` dans `Eudoria.uproject` ; si ça ne
  suffit pas, **plan de repli (décision D4)** : un **projet séparé sans C++** `E:\Dev\FabImport` (Blueprint seul,
  donc jamais compilé par UBT) où le plugin Fab importe les assets, puis **migration** (« Migrer… » de l'éditeur) vers
  le contenu d'Eudoria ; et on désinstalle Fab du moteur si la compilation d'Eudoria reste cassée.
  Autre repli : téléchargement depuis fab.com (FBX/glTF) et **import par script Python** avec Nanite activé.

## 5. Les assets : choix, licences, tailles, et surtout où ils vivent (point 2)

### 5.1 Ce dont la scène a besoin
| Rôle | Source | Licence | Taille |
|---|---|---|---|
| Personnage (Manny) + animations de base | Moteur (`TemplateResources`), **sélection** de fichiers | Contenu du moteur, licence d'Unreal Engine | ~40–60 Mo estimés (sans `ABP_Unarmed` ni Control Rig) |
| Sol (surface scannée) | Megascans (Fab) | Licence standard Fab (à vérifier par fiche) | à mesurer |
| 4 à 6 rochers / falaises (Nanite) | Megascans | idem | à mesurer |
| 3 à 5 petits éléments (débris, souches, plantes basses) | Megascans | idem | à mesurer |
| *Optionnel* 1 arbre | Megaplants (UE 5.7+) | à vérifier (statut gratuit non confirmé) | à mesurer |
| Ciel, soleil, nuages, brouillard | Acteurs du moteur | — | 0 |

**Budget proposé : 5 Go au plus sur E:** pour les assets, plus le cache de données dérivées (Nanite, textures
compressées) qui grossira de quelques Go dans `E:\Dev\UnrealCache`. Les tailles des Megascans dépendent du niveau de
qualité choisi au téléchargement (je ne les connais pas avant de voir les fiches) : **on remplit le tableau ensemble
(nom, lien, licence lue sur la fiche, niveau de qualité, taille) et tu le valides avant tout téléchargement.** Ce
tableau devient `docs/render-test/assets.md` (commité : c'est la « recette » pour tout retrouver).

### 5.2 Vérification des licences
Pour chaque asset : licence lue **sur sa fiche Fab** le jour de l'ajout, notée avec la date. On écarte tout asset dont la
licence n'est pas la licence standard (ou CC0), et tout asset qui apporte un **Blueprint avec logique** (il ferait
échouer notre test de règle, et il n'a rien à faire dans une scène de rendu).

### 5.3 Où ils vivent : **recommandation — hors du dépôt, re-téléchargeables** (décision D1)
| | Commités (Git LFS) | **Hors du dépôt (recommandé)** |
|---|---|---|
| Quota GitHub (10 Gio de stockage, 10 Gio de téléchargement / mois) | Consommé **définitivement** : l'historique garde chaque version, et supprimer un fichier LFS ne rend pas le quota (il faut supprimer le dépôt). Chaque clonage complet consomme aussi le téléchargement. | 0 |
| Licence | « Redistribution seule interdite » ; **le texte de la licence (fab.com/eula, lu le 2026-11-27) autorise le partage avec des collaborateurs « par le biais d'un référentiel privé »** → permis, contrairement à ce que laissaient croire les articles | Aucune question |
| Reproductibilité | Immédiate | Par la recette `docs/render-test/assets.md` + un script qui vérifie la présence et la taille |
| Usage | Scène de **test**, jetable | Adapté |

Concrètement :
- dossiers ignorés par git : le dossier d'import de Fab (`unreal/Content/Fab/`, chemin exact confirmé en partie A),
  `unreal/Content/Characters/` (copie du moteur) et `unreal/Content/RenderTest/` (la carte, § 6.1) ;
- `tools/dev/setup-render-test.ps1` : copie la sélection du mannequin depuis le moteur (aucun téléchargement), vérifie
  la présence des assets Fab listés, et dit clairement ce qui manque ;
- **réserve de quota** : on garde le LFS pour le contenu qui nous appartient (étape 2 et suivantes).

## 6. La scène (point 3)

### 6.1 La carte : construite par un script Python (décision D2)
`unreal/Scripts/build_render_test_map.py` (lancé par l'éditeur en ligne de commande) crée
`/Game/RenderTest/L_RenderTest` : sol, rochers et débris placés de façon **déterministe** (graine fixe, quelques
centaines d'instances pour solliciter Nanite), une arche ou un surplomb rocheux (rebonds de lumière pour Lumen),
`DirectionalLight` (soleil) + `SkyAtmosphere` + `SkyLight` (capture en temps réel) + `VolumetricCloud` +
`ExponentialHeightFog` + un `PostProcessVolume` global, un `PlayerStart`, et **5 points de vue de mesure** (acteurs
`TargetPoint` étiquetés `Eudoria.Benchmark.1` à `.5`). Le mode de jeu de la carte pointe vers notre classe C++.
Recommandation : carte **non commitée** (elle dépend d'assets hors dépôt, et le script la refait à l'identique) ;
alternative : la commiter en LFS (verrouillée), quelques centaines de Ko.

### 6.2 Réglages de rendu (`Config/DefaultEngine.ini`, en texte)
Écrits explicitement : `r.DynamicGlobalIlluminationMethod=1` (Lumen), `r.ReflectionMethod=1` (reflets Lumen),
`r.GenerateMeshDistanceFields=True` (Lumen logiciel), `r.Shadow.Virtual.Enable=1` (déjà là), Nanite activé sur les
maillages au moment de l'import. Lancé en **Lumen logiciel** ; le **Lumen matériel** (lancer de rayons de la RX 9060 XT)
est mesuré en plus si tu le veux (décision D6), par une option de ligne de commande, sans changer le réglage commité.

### 6.3 Le personnage à la troisième personne, en C++ (sans aucun Blueprint)
Dans `Source/Eudoria/…/RenderTest/` (le module du client ; l'avatar partagé entre mondes viendra dans `EudoriaCore` à
l'étape 2 ou 3 — pas d'anticipation ici) :
- `AEudoriaRenderTestGameMode`, `AEudoriaRenderTestPlayerController`, `AEudoriaThirdPersonCharacter` :
  bras de caméra (`SpringArm`) + caméra, déplacement relatif à la caméra, marche / course (Maj), saut (Espace).
- **Entrées créées en C++** (actions et contexte d'Enhanced Input construits au démarrage) → **aucun `.uasset`
  d'entrée**. Touches : **ZQSD** (clavier français) **et flèches**, souris pour la caméra, manette (décision D8).
- **Animation sans graphe (décision D3)** : mode « nœud unique » d'Unreal piloté par le C++ : l'espace de mélange
  `BS_Idle_Walk_Run` reçoit la vitesse à chaque image (`SetBlendSpacePosition`) ; en l'air, le C++ passe aux animations
  de saut / chute, puis revient. On ne copie **ni `ABP_Unarmed` ni les Control Rig** → le test « aucune logique
  Blueprint » reste vrai sur tout `/Game`. Perte acceptée : pas d'ajustement des pieds au sol (IK).
- Chemins des assets (maillage, espace de mélange, animations, carte) dans un réglage texte
  (`Config/DefaultGame.ini`, classe de réglages C++), comme `CoreBaseUrl`.

### 6.4 Ce qui se passe après « Bienvenue »
- Écran « Bienvenue » : nouveau bouton **« Entrer dans la scène de test »**. Si la carte ou les assets manquent, le
  bouton est grisé avec le message « Scène de test absente : lancer `tools/dev/setup-render-test.ps1` ».
- Clic → chargement de la carte ; la session reste ouverte (sous-système de `GameInstance`).
- **Échap** → petit menu en C++ (UMG) : « Reprendre », « Retour à l'accueil » (revient à « Bienvenue, <pseudo> »),
  « Se déconnecter » (déconnexion au noyau puis écran « Se connecter »).
- Si le jeton expire pendant la visite : rien ne se passe dans la scène (aucun appel au noyau) ; le renouvellement
  existant agira au prochain appel (retour à l'accueil, déconnexion).

## 7. Méthode de mesure (point 4)

### 7.1 Conditions
- **Version empaquetée « Development »** (cuisinée, hors éditeur) dans `E:\Dev\Builds\Eudoria` (décision D7) :
  l'éditeur fausse la RAM et le processeur. Les commandes de mesure restent disponibles en « Development ».
- Plein écran **1920 × 1080** (ton écran), **synchro verticale coupée**, **pas de limite d'images/s**, TSR (anti-crénelage
  par défaut d'Unreal) au pourcentage de résolution de chaque niveau.
- Poste au calme : rien d'autre d'ouvert (ni jeu, ni navigateur lourd) ; **noyau et Docker lancés** (il faut se connecter)
  et comptés dans la RAM du système ; mesure de la RAM « au repos » avant de lancer le client.
- Un **premier passage de chauffe** est jeté (compilation des shaders et des états du GPU) ; les **saccades** de ce
  premier passage sont notées à part : c'est ce que vivra un joueur la première fois.

### 7.2 Le parcours de mesure (automatique, reproductible)
Touche **F8** dans la scène (ou option `-EudoriaBenchmark` au lancement, après connexion) : pour chaque niveau de
qualité, la caméra va sur chacun des 5 points de vue (10 s de stabilisation, 20 s de mesure), puis fait un trajet
continu entre eux (streaming, Nanite en mouvement). Pendant ce temps :
- **dans le jeu (C++)** : temps de chaque image, et par image les temps **Game** (logique), **Draw** (préparation du
  rendu, processeur) et **GPU** (mêmes chiffres que `stat unit`) ; résumé par segment : images/s moyennes et médianes,
  **1 % les plus lentes**, 99e centile du temps d'image, nombre d'images > 33 ms et > 100 ms. Écrit en JSON dans
  `Saved/Benchmarks/`. Le **profileur CSV** d'Unreal tourne en parallèle (contrôle croisé, fichiers bruts) ;
- **hors du jeu (`tools/dev/measure-render.ps1`)**, une mesure par seconde : RAM du processus (privée et « working
  set »), **RAM libre du système**, **mémoire vidéo dédiée** utilisée par le processus et par la carte (compteurs GPU de
  Windows, indépendants d'Unreal), utilisation du fichier d'échange ;
- **une capture `ProfileGPU` par niveau** : répartition du temps GPU (Lumen, Nanite, ombres virtuelles, TSR, brouillard),
  pour savoir *quoi* alléger si besoin. Unreal Insights seulement pour comprendre une anomalie.

### 7.3 Niveaux de qualité testés
| Passage | Niveau (scalabilité d'Unreal) | Pourquoi |
|---|---|---|
| 1 | **Haute** (2) | **Critère de la ROADMAP** |
| 2 | **Épique** (3) | Marge restante, cible « photoréaliste » de l'ADR-0003 |
| 3 | **Moyenne** (1) | Lumen y est désactivé par Unreal : coût réel de Lumen par différence, et piste pour les configurations modestes |
| 4 | Cinématique (4) | Une seule fois, pour information |
| 5 | Haute + **Lumen matériel** | Optionnel (D6), relancement avec le lancer de rayons activé |

Chaque passage est fait **2 fois** (on garde les deux pour juger la stabilité).

### 7.4 « Fluide en Haute » : seuils proposés (décision D5)
- images/s **médianes ≥ 60** et **1 % les plus lentes ≥ 45 i/s** ; 99e centile ≤ 25 ms ;
- après la chauffe, **aucune image > 100 ms** ;
- **mémoire vidéo ≤ 12 Go** (marge sur 16) ; **RAM libre du système ≥ 2 Go** et pas d'emballement du fichier
  d'échange (tes 16 Go sont la vraie limite probable).

### 7.5 Résultats
`docs/perf/2026-xx-xx-1.7-rendu.md` : conditions (pilote, version d'Unreal, réglages), tableau par niveau, captures
d'écran de la scène, répartition GPU, conclusion. Les fichiers bruts restent hors du dépôt (`E:\Dev\Perf`). Puis
**ADR-0003** : ajout d'une section « Validation sur le poste du porteur » avec les chiffres (ou, si ce n'est pas fluide,
un point avec toi sur la suite — l'ADR n'est pas changé de moi-même).

## 8. Tests automatisés
- **Unitaires C++** : choix de l'animation selon vitesse / état en l'air ; construction des entrées (ZQSD + flèches
  présentes) ; lecture et validation des réglages (chemins vides refusés) ; statistiques du parcours de mesure
  (moyenne, médiane, centiles, comptage des longues images) sur des séries connues.
- **Intégration Unreal** (contenu présent) : la carte se charge, le personnage apparaît et est contrôlé, la caméra est
  attachée, une entrée de déplacement le fait avancer, Échap ouvre le menu, « Retour à l'accueil » rouvre « Bienvenue ».
  Contenu absent → test **marqué « ignoré » avec le message clair**, pas « réussi » en silence.
- **Règle Blueprint** : `Eudoria.Editor.NoBlueprintLogic` repasse avec **tout** le contenu importé.
- **Script** : `setup-render-test.ps1` testé à la main (contenu absent, partiel, complet), comme `start-db.ps1`.
- Les 38 tests Unreal et 364 tests .NET existants repassent ; 0 avertissement dans notre code ; quelques
  **mutations** (touche retirée, centile faussé, garde « contenu absent » retirée) doivent faire échouer un test.

## 9. Fichiers créés / modifiés (prévision)
- `unreal/Source/Eudoria/{Public,Private}/RenderTest/` : mode de jeu, contrôleur, personnage, animation, menu Échap,
  parcours de mesure, réglages ; `Private/Tests/` correspondants ; `UI/EudoriaWelcomeScreen.*` (bouton).
- `unreal/Scripts/build_render_test_map.py` ; `unreal/Config/DefaultEngine.ini`, `DefaultGame.ini`.
- `unreal/Eudoria.uproject` (plugin Fab : selon § 4.3).
- `tools/dev/setup-render-test.ps1`, `tools/dev/measure-render.ps1`, `tools/dev/package-client.ps1`.
- `.gitignore` (dossiers du § 5.3) ; `docs/render-test/assets.md` ; `docs/perf/…` ; `docs/SETUP.md` (Fab, cache,
  contenu de test) ; `docs/ARCHITECTURE.md` ; `docs/decisions/0003-…` (validation) ; `docs/PROGRESS.md` ; `docs/ROADMAP.md`.

## 10. Ce que tu feras à la main (point 5)
| # | Où | Action | Quand |
|---|---|---|---|
| M1 | Lanceur Epic | Retirer puis réinstaller le plugin Fab sur le moteur 5.8 (§ 4.1) — je te guide pas à pas | Début de A |
| M2 | Lanceur Epic | Paramètres → cache « Vault » vers `E:\Dev\EpicVaultCache` (si l'option existe) | Début de A |
| M3 | Éditeur | `Fab.ShowSettings` → cache vers `E:\Dev\FabCache` (si je ne peux pas l'écrire moi-même dans un `.ini`) | Début de A |
| M4 | fab.com (ton compte) | Lire la licence et **ajouter à ta bibliothèque** chaque asset du tableau validé (accepter des conditions, c'est à toi) | A, après validation du tableau |
| M5 | Éditeur, fenêtre Fab | Importer chaque asset dans le projet au niveau de qualité indiqué (ou dans `E:\Dev\FabImport` si repli) | A |
| M6 | Client | Te connecter, entrer dans la scène, **regarder** (rendu, défauts visibles), marcher/courir/sauter, puis lancer la mesure (F8) **sans toucher le PC** pendant ~15 min | C |
| M7 | — | Me dire ton ressenti (fluidité, saccades, beauté), puis valider (ou non) la 1.7 | Fin |

Je fais tout le reste : scripts, code, carte, empaquetage, analyse des mesures, documents.

## 11. Décisions à prendre
| # | Question | Ma recommandation |
|---|---|---|
| D1 | Où vivent les assets Fab et le mannequin ? | **Hors du dépôt**, re-téléchargeables (recette + script) |
| D2 | La carte de test : générée par script et non commitée, ou commitée en LFS ? | **Générée, non commitée** |
| D3 | Animation : C++ en « nœud unique » (sans IK), ou `ABP_Unarmed` du moteur avec une exception dans la règle Blueprint ? | **C++ nœud unique** (la règle reste sans exception) |
| D4 | Si le bug `FabToolset` casse notre compilation : projet d'import séparé sans C++, ou téléchargement fab.com + import Python ? | **Projet d'import séparé** d'abord, Python en second repli |
| D5 | Seuils de « fluide en Haute » (§ 7.4) | Ceux du § 7.4 |
| D6 | Mesurer aussi le Lumen matériel ? | **Oui**, en passage supplémentaire |
| D7 | Mesures dans une version empaquetée Development (sur E:) ? | **Oui** |
| D8 | Touches : ZQSD + flèches + manette ? | **Oui** |

### 11.1 Décisions du porteur (2026-11-27)
D1 à D8 : **recommandations retenues**. Deux compléments :
1. **D3** : animation en C++ « nœud unique » acceptée **pour ce test** ; point ouvert ajouté à l'ADR-0003 et à la
   ROADMAP (étape 2, évaluation de MetaHuman) : les Animation Blueprints et Control Rig sont l'outil standard d'un
   avatar réaliste ; la règle « aucune logique Blueprint » sera précisée pour eux, avec une décision du porteur à
   l'étape 2.
2. **Mesures** : campagne 1 avec **16 Go** comme prévu ; **campagne 2 identique** (même scène, même parcours, mêmes
   niveaux) **après le passage à 32 Go**, pour comparer. Les deux sont décrites dans `docs/perf/README.md` ; le
   parcours et les scripts de mesure doivent donc rester **rejouables tels quels** (version de la carte et du parcours
   notée dans chaque résultat).

## 12. Risques
- **Bug Fab / compilation C++** (§ 4.3) : vérifié en tout premier, replis prévus.
- **16 Go de RAM** : la première compilation des shaders (Lumen, Nanite, SM6) lance beaucoup de processus de
  compilation ; risque de manque de mémoire. Parade : limiter leur nombre dans un réglage **utilisateur** (pas commité),
  comme on l'a fait pour UBT ; éditeur seul ouvert pendant ce temps. L'empaquetage repasse par là (long : à lancer en
  arrière-plan).
- **Dépendances cachées du mannequin** : le maillage peut référencer des assets non copiés (ex. Control Rig). Le
  script vérifie les références après copie et s'arrête avec la liste des manquants.
- **Réglage du cache Fab inefficace** : parade du § 4.2 (vider après import), contrôle de C: avant/après.
- **Tailles Megascans inconnues** : rien n'est téléchargé avant ton accord sur le tableau.
- **Statut « gratuit » des Megascans** : sources secondaires ; vérifié sur chaque fiche.
- **Mesures bruitées** (comme en 1.4) : 2 passages, PC au calme, RAM de base notée.

## 13. Commits prévus (petits)
1. `chore(unreal): ignore local render-test content` (+ `docs/render-test/assets.md` vide, à remplir) — partie A
2. `feat(tools): add setup-render-test.ps1 (mannequin copy, content check)`
3. `docs(setup): document the Fab plugin, its cache and the test content` → **point de contrôle A**
4. `feat(unreal): third-person character, input and animation in C++` (+ tests)
5. `feat(unreal): build the render test map with a Python script` (+ réglages Lumen)
6. `feat(unreal): enter the render test from the welcome screen; Escape menu` (+ tests)
7. `feat(unreal): add the render benchmark` (+ tests des statistiques)
8. `feat(tools): add measure-render.ps1 and package-client.ps1`
9. `docs(perf): render test results on the owner's PC` + `docs(adr): ADR-0003 validation` + PROGRESS / ROADMAP / ARCHITECTURE

## 14. Dépendances
Aucune nouvelle librairie. Outils et contenus : plugin **Fab** d'Epic (déjà prévu par la ROADMAP), **assets Megascans**
gratuits (licence par fiche), **contenu du moteur** (mannequin). Rien d'installé sans ton accord (M1).

## 15. Partie A — réalisation (2026-11-27)

Détail : `docs/render-test/assets.md` (import, mesures) et `docs/PROGRESS.md`. En bref : plugin Fab 0.0.23 sur E: (la
compilation C++ passe ; le bug `FabToolset` ne touche que la 0.0.22), cache Fab sur E: (réglage écrit par script,
relu par l'éditeur ; `FabLibrary` jamais créé sur C:), 13 assets en « High » (1,3 Go), Nanite partout, mannequin
copié depuis le moteur (sans Animation Blueprint), scripts de vérification et d'entretien.

## 16. Partie B — réalisation et écarts (2026-11-27)

**Livré** (commits 4 à 6 du § 13, plus deux commits de correction) :
- personnage à la troisième personne en C++ (`AEudoriaThirdPersonCharacter`) : marche 300 cm/s et course 600 cm/s,
  **exactement les vitesses des échantillons** de l'espace de mélange (lu dans l'asset : axes direction −180…180 et
  vitesse 0…600), donc pas de glissement des pieds ; animation en **nœud unique pilotée par le C++** (logique pure
  `EudoriaLocomotion` : sol / saut / chute / réception, position dans l'espace de mélange), aucune Animation Blueprint ;
- entrées construites en C++ à l'exécution (ZQSD, flèches, souris, manette ; Échap / Start pour le menu) : aucun
  `.uasset` d'entrée ;
- carte construite par `unreal/Scripts/build_render_test_map.py` (graine fixe 1707) : sol, falaise, 76 rochers ou
  bois, 260 fougères, 160 débris, 4 murs invisibles, 5 points de vue de mesure, mode de jeu de la carte ; Lumen et
  Nanite écrits dans `DefaultEngine.ini` ;
- bouton « Entrer dans la scène de test » sur « Bienvenue » (grisé, avec la commande à lancer, si le contenu manque) ;
  menu Échap (Reprendre, Retour à l'accueil, Se déconnecter) ; au retour, « Bienvenue » si la session est ouverte ;
- **tests** : 7 tests `Eudoria.RenderTest.*` (états de l'animation, position dans l'espace de mélange, touches et sens
  de chaque touche, réglages, personnage dans un monde jetable avec le vrai maillage, règles d'entrée et de sortie,
  contenu réel de la carte : 1 départ, 5 points de vue, objets Fab tous Nanite) ; **45 tests Unreal passent**, dont les
  4 d'intégration avec le noyau ; 3 mutations détectées (touche Q, réception interrompue, retour vers « Bienvenue ») ;
- **essai à l'écran** : vérifié par moi (captures de la seule fenêtre du jeu, scène ouverte directement avec
  `BugItGo`), puis par le porteur : rendu jugé très réaliste, déplacements, animations et shaders corrects.

**Écarts et défauts trouvés en route :**
- **maillages « ouverts »** : beaucoup de scans Megascans n'ont qu'une face ; vus de dos, ils sont invisibles (la
  falaise entière l'était au premier lancement). Solution, à la demande du porteur, **sans matériau « deux faces »** :
  `unreal/Scripts/fab_mesh_geometry.py` **mesure** chaque maillage (arêtes de bord, après fusion des sommets dédoublés
  par les coutures de texture) et le classe : fermé, ouvert en dessous (bord enfoui, aucune inclinaison), ouvert sur un
  côté (falaise, paroi, corniche, racines : **seulement dos à un mur invisible** de la zone de jeu, le dos 20 cm dans le
  mur ; le script refuse de les semer ailleurs), feuillage à matériau deux faces d'origine (fougère). La zone de jeu
  passe de 100 × 100 m à **67 × 61 m** ; les murs arrêtent aussi la caméra ; les bouts de la falaise dépassent des murs.
  Vérifié sur 6 vues piégeuses (le long de chaque mur, de biais, depuis un coin) ;
- la fougère en « High » : matériau sans le réglage « utilisé avec Nanite » → matériau par défaut en jeu ; corrigé par
  `enable_fab_nanite.py` sur les 4 matériaux de base Fab ;
- avertissement « SpawnActor failed » au démarrage de la scène (aucune classe d'interface) → interface vide d'Unreal ;
- Unreal 5.8 a renommé `volumetric_fog` (→ `enable_volumetric_fog`) ; l'éditeur refuse de recréer une carte existante :
  `setup-render-test.ps1 -BuildMap` vide le dossier généré avant et après un échec (une carte à moitié construite ne
  passe jamais pour la bonne) ;
- **intégration au lieu d'un test « charge la carte et joue »** prévu au § 8 : un test automatique ne peut pas
  posséder un personnage hors du jeu ; il est remplacé par le test du contenu réel de la carte, le test du personnage
  dans un monde jetable, et l'essai à l'écran ;
- le **sens de la souris** (haut/bas) reste à confirmer par le porteur (pas d'inversion signalée lors de son essai) ;
- **décision du porteur pendant la partie B : ADR-0008** (première personne sur PC comme en VR) ; la scène de test
  reste à la troisième personne.

## 17. Partie C — réalisation et écarts (2026-11-28)

**Livré** (commits 7 à 9 du § 13) :
- **parcours de mesure** dans le jeu (`AEudoriaRenderBenchmark`, F8 ou `-EudoriaBenchmark`) : chauffe, puis par niveau
  et par passage les 5 points de vue (5 s de stabilisation, 15 s de mesure) et un trajet de 30 s ; statistiques par
  segment en JSON (`Saved/Benchmarks/`) ; repères de segment dans le profil CSV d'Unreal ; une capture `ProfileGPU` par
  niveau ; le jeu se ferme seul en mode automatique. Logique pure testée (`EudoriaBenchmark` : statistiques, programme,
  lecture des niveaux) ;
- `tools/dev/package-client.ps1` (version « Development » cuisinée dans `E:\Dev\Builds\Eudoria`, ~3 min) et
  `tools/dev/measure-render.ps1` (lance le jeu, relève RAM et mémoire vidéo de l'extérieur chaque seconde, découpe le
  CSV par segment, range tout dans `E:\Dev\Perf\<date>-<tag>` avec un `summary.md`) ;
- **campagne 1 (16 Go)** : `docs/perf/2026-11-28-1.7-rendu-16go.md` ; **Haute fluide avec une large marge** (116 i/s
  au pire) ; section « Validation » ajoutée à l'ADR-0003 ; critère de la ROADMAP coché ;
- **tests** : 9 tests `Eudoria.RenderTest.*` (2 nouveaux : statistiques et programme du parcours, dont la lecture de la liste des niveaux) ; la cible de jeu compile aussi (elle est désormais
  compilée avant chaque empaquetage).

**Écarts et défauts trouvés en route :**
- **mesure sans connexion** : la campagne ouvre la scène directement (`/Game/RenderTest/L_RenderTest`), sans noyau ni
  Docker ; plus proche du PC d'un joueur (le noyau sera sur un serveur), et sans action du porteur pendant la mesure.
  F8 reste disponible dans la scène après connexion ;
- **temps « Draw »** : le compteur du fil de rendu lu dans le moteur n'est rempli que quand les statistiques d'Unreal
  tournent (0 ms la plupart du temps) → les temps Render, RHI et GPU et la mémoire vidéo viennent du **profil CSV**,
  découpé par les repères ;
- **chauffe** : 20 s ne suffisaient pas ; la version empaquetée compile ses états graphiques (PSO) pendant ~40 s, ce qui
  doublait tous les temps processeur → la chauffe dure jusqu'à la fin de ces compilations (45 s à 3 min) ;
- **empaquetage** : deux échecs de compilation (fonctions Nanite réservées à l'éditeur dans un test) → la cible de jeu
  est compilée avant d'empaqueter ;
- **script de mesure** : argument collé (`-windowed-ResX`), lanceur surveillé à la place du jeu, repères CSV non reconnus
  (le profileur ajoute l'heure), accents illisibles par PowerShell 5.1 (fichier sans BOM) — corrigés et vérifiés sur
  deux essais courts ;
- **campagne en deux lancements** : `FParse::Value` d'Unreal s'arrête à la première virgule par défaut ; le premier
  lancement n'a mesuré que Haute → corrigé (fonction testée avec des virgules), puis Épique, Moyenne et Cinématique
  mesurées dans les mêmes conditions ;
- **programmes ouverts pendant la campagne** (Chrome, Discord, Spotify, Steam, lanceur Epic, Docker : ~2,8 Go) :
  noté dans les résultats ; la RAM libre n'est jamais descendue sous 4 Go ;
- **non fait** : Lumen matériel (D6 : demande une seconde version empaquetée avec le lancer de rayons) ; dépouillement
  de `ProfileGPU` (tableau du journal difficile à lire automatiquement) ; tests de mutation du parcours (seulement le
  test de lecture des niveaux, écrit après le défaut réel).

## Sources consultées
- Forum Epic, bug `FabToolset` avec Fab 0.0.22 / UE 5.8.4 :
  https://forums.unrealengine.com/t/ue-5-8-4-launcher-install-c-build-fails-with-ruleserror-fabtoolset-after-fab-plugin-0-0-22-is-installed/2846815
- Megascans de nouveau gratuits : https://digitalproduction.com/2026/11/13/quixel-megascans-free-again/ et
  https://indietooling.com/posts/megascans-free-fab-again (licence Fab : https://www.fab.com/eula)
- Cache du plugin Fab (retours d'utilisateurs) : https://forums.unrealengine.com/t/can-i-change-where-the-plugin-saves-downloads/2146686
