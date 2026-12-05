# Plan — Sous-étape 2.3 : le contenu avatar dans Eudoria

- **Statut :** ✅ **Validé par le porteur le 2026-12-04** (décisions au § 3 bis) ; étape 1 faite, **point de contrôle 1 validé le
  2026-12-04** (§ 9.7) ; plugins activés et script de mise en place écrit (§ 9.8, 9.9) ; copie intacte vérifiée,
  contenu d'Epic en place, **règle R1** (étape 6), **retouches sans les visages** (étape 3) et **`CO_Eudoria`** (étape 4)
  faits (§ 9.10) ; point de contrôle 2 répondu le 2026-12-05 (§ 9.12) ; **session autonome n° 5** (§ 9.13) : **29 visages
  fabriqués**, morphoses sans le cou (couture immobile, mesurée), test des coiffures, captures des corps masculins ;
  **point de contrôle 3 : en attente du porteur** (§ 9.14 : emplacement des morphoses, corps masculin).
- **Branche :** `etape-02-avatars`.
- **Liée à :** ADR-0003 (C++, scripts Python), ADR-0005 (Git LFS), ADR-0009 (avatars), ADR-0010 (règle R1) ;
  plan 2.1 § 13–14 ; plan 2.2 (format et catalogue).

## 1. Objectif

À la fin de la 2.3, le projet Unreal **d'Eudoria** (et plus seulement le prototype) contient de quoi fabriquer un
avatar : le contenu d'Epic mis en place par script, l'objet Mutable, les morphoses de visage, et des tests qui
surveillent tout ça. **On ne voit encore aucun avatar dans le jeu** : c'est la 2.4.

**Hors de la 2.3 :** l'avatar dans le client (2.4), l'éditeur d'avatar (2.5), la première personne (2.6), le réglage des
performances (2.7).

## 2. Ce qu'on sait déjà (mesuré)

| Sujet | Constat |
|---|---|
| Source | l'exemple **Mutable Sample** d'Epic (Fab), déjà sur le PC : `E:\Dev\Proto\AvatarEval` (8 Go en tout) |
| Partie probablement utile | `MetaHumans` 859 Mo + `ExternalAssets` 280 Mo + `Shared` 196 Mo + `Showcase/COs` 5 Mo ≈ **1,3 Go** (à confirmer par la liste exacte des dépendances) |
| Partie inutile | `P1` (2,9 Go, nos essais), `Character` (2,2 Go), `Fab` (1,3 Go), cartes et armes de l'exemple |
| Ce que le joueur règle aujourd'hui | 4 visages mélangés (Ada, Vivian, Kelvin, Lorenzo), 2 coiffures, haut / bas / chaussures (avec ou sans) |
| Retouches faites aux fichiers d'Epic (prototype) | 3 morphoses ajoutées au visage ; réglage « morphoses temps réel » de l'objet Mutable ; solveur de l'afro (« Angular Springs ») ; squelettes déclarés compatibles |
| Scripts d'essai réutilisables comme modèle | `p3_setup.py`, `p3_morphs_v2.py`, `p9_groom_solver.py`, `p4_anim_setup.py`, `p1_build_faces2.py` |
| Piège | l'objet Mutable doit être **compilé** avant qu'on puisse lire ses options (constaté le 2026-12-03 : liste vide sinon) |

## 3. Décisions que je te demanderai

| # | Question | Choix possibles | Ma recommandation |
|---|---|---|---|
| D1 | **Objet Mutable : lequel ?** | (a) celui d'Epic, retouché par script, hors du dépôt ; (b) **notre copie** `CO_Eudoria`, dans le dépôt (LFS, ~5 Mo) ; (c) un objet neuf construit de zéro | **(b)** : il est à nous, versionné et verrouillable ; les gros fichiers d'Epic qu'il utilise restent hors du dépôt |
| D2 | **Notre copie d'un fichier d'Epic dans un dépôt privé GitHub** : accepté ? | oui / non | **À vérifier d'abord** dans la licence Fab « standard » (je ne suis pas juriste). Si tu as un doute : (a) |
| D3 | **Retouches des fichiers d'Epic** (morphoses, solveur, squelettes) | (a) refaites par script à chaque mise en place ; (b) fichiers modifiés dans le dépôt | **(a)** : rien de lourd dans le dépôt, et rejouable après une mise à jour |
| D4 | **Combien de visages** dans la première bibliothèque ? | 4 (aujourd'hui) / environ 8 / les 29 d'Epic | **environ 8** : assez pour des mélanges variés ; chaque visage demande ~4 min de fabrication, et de la mémoire dans le jeu (à mesurer). Les textures 2K des visages viennent d'un service en ligne d'Epic : **connexion à ton compte Epic** nécessaire (constaté en P1) |
| D5 | **Un seul corps (féminin)** pour l'instant, ou aussi un corps masculin ? | un / deux | **Un** en 2.3 ; le deuxième corps en sous-étape à part : l'exemple n'en fournit pas, il faut le construire |
| D6 | **Couleurs** (peau, yeux, cheveux, vêtements) dès la 2.3 ? La ROADMAP demande « apparence de base, couleurs, quelques vêtements » | oui / plus tard | **Oui pour la teinte de peau et la couleur des cheveux**, si un essai court (une demi-journée) réussit ; sinon sous-étape à part. Cela **change le format** (des nombres en plus des choix) : le contrat passerait en 1.6.0 |
| D7 | **Condition C4** (au plus bas niveau de détail, le visage redevient Ada) | chercher la cause, limité à une demi-journée / interdire ce niveau | **Chercher, puis interdire ce niveau** si on ne trouve pas, en mesurant le coût |
| D8 | **Plugins à activer dans Eudoria** : Mutable, HairStrands, HairStrandsMutable (expérimental), MutableClothing, RigLogic, MetaHuman SDK | liste à valider | Activer **seulement** ceux dont la liste des dépendances prouve le besoin ; je te donne la liste avant |
| D9 | **Nouveau catalogue** : remplacer `eudoria-avatar-1` ou publier `eudoria-avatar-2` ? | remplacer / nouveau | **Nouveau** : la règle « un catalogue publié ne change plus » reste simple, et cela teste le vrai passage de l'un à l'autre |

## 3 bis. Décisions du porteur (2026-12-04)

| # | Décision |
|---|---|
| D1 / D2 | **Notre copie `CO_Eudoria`, dans le dépôt privé (LFS)**, **après avoir revérifié dans la licence Fab** que c'est permis ; **en cas de doute : arrêt et question au porteur** |
| D3 | Recommandation : retouches des fichiers d'Epic **refaites par script** à chaque mise en place |
| D4 | **29 visages** (précision du porteur, 2026-12-04 : **on garde les 29 même si c'est plus lent ou plus lourd** avec 16 Go ; si la mémoire coince, travail **par lots**, éditeur fermé entre deux lots, mesures de RAM notées ; 32 Go attendus vers Noël). Initialement : 29 s'ils restent **hors du dépôt**, 8 s'ils devaient aller dans le dépôt. Vérifier aussi que leurs **données dérivées** (morphoses dans `CO_Eudoria`, etc.) ne font pas exploser la taille du dépôt, et **mesurer la mémoire dans le jeu avec 29 visages** ; si c'est trop lourd, proposer un nombre au porteur |
| D5 | **Les deux corps (féminin et masculin) dès la 2.3** |
| D6 | **Oui** : teinte de peau et couleur des cheveux, **si l'essai court réussit** (contrat 1.6.0). **Méthode (b)**, décidée le 2026-12-05 (point de contrôle 2, § 9.12) : couleurs **appliquées en C++ par le jeu** sur les matériaux générés ; essai court avec l'**acteur avatar (2.4)** ; `CO_Eudoria` **jamais modifié à la main** |
| D7 | Recommandation : chercher la cause de C4 (une demi-journée au plus), puis interdire ce niveau de détail si on ne trouve pas, en mesurant le coût |
| D8 | Recommandation : n'activer **que** les plugins dont la liste des dépendances prouve le besoin ; liste présentée au point de contrôle 1 |
| D9 | **Nouveau catalogue `eudoria-avatar-2`**, avec la **conversion des avatars existants** (de `-1` vers `-2`) |

Conséquences sur les étapes ci-dessous : l'étape 1 vérifie aussi la licence Fab (D2) ; l'étape 4 couvre les deux corps
(D5) ; l'étape 5 publie `eudoria-avatar-2` et la conversion côté noyau (D9) ; la mesure de mémoire avec 29 visages est
faite dès que les visages sont en place (D4). **Le porteur sera prévenu avant toute connexion à son compte Epic.**

## 3 ter. Licence Fab : vérification (D2, 2026-12-04)

Texte lu : **Fab End User License Agreement** (texte complet, juridiquement contraignant, sur fab.com/eula, « Last updated :
October 1st, 2024 » pour le résumé), le 2026-12-04. Je ne suis pas juriste ; ce qui suit est une lecture, pas un avis.
- **§ 3 a** (licence standard) : droit d'**utiliser, reproduire et modifier** le contenu **en privé**, « however you want »
  tant que l'accord est respecté → **notre copie modifiée `CO_Eudoria` est permise.**
- **§ 5 a** (partage du contenu seul) : interdit, **sauf** avec des collaborateurs du projet, « directly or through a
  third-party repository » ; l'exemple donné est un **dépôt privé en ligne** → un dépôt **privé** GitHub est expressément
  prévu, même avec des collaborateurs ; ici, seul le porteur y a accès.
- **§ 4 c** : un jeu qui **inclut** le contenu peut être distribué aux joueurs (le contenu n'y sert qu'au jeu) ;
  **interdit** : redistribuer le contenu **seul** (§ 5 a, résumé : « on a standalone basis »).
- Le contenu **publié par Epic** sur Fab (comme l'exemple Mutable) relève de **ce même accord** (le § 14 parle du contenu
  « created by Epic and originally provided to you by Epic under this Agreement »).
- **§ 16 l** (IA) : le contenu marqué « NoAI » ne peut pas servir à entraîner une IA générative (déjà exclu : ADR-0009).

**Conclusion : pas de doute → D1/D2 appliquées** (copie `CO_Eudoria` dans le dépôt **privé**, LFS). **Conditions à
respecter** : le dépôt **reste privé** ; un futur collaborateur n'y aura accès que pour travailler sur Eudoria (§ 5 a) ;
si le dépôt devait un jour devenir **public**, `CO_Eudoria` (et tout fichier dérivé d'un contenu Fab) devrait en sortir
avant. Les fichiers MetaHuman restent hors du dépôt (ADR-0009). Une ligne dans l'ADR-0006 (dépôt privé) le rappellera.

## 4. Étapes proposées

1. **Liste exacte** des fichiers nécessaires (dépendances de l'objet Mutable, par script Python) et des plugins ;
   tailles réelles. → **point de contrôle : tu valides D2, D3, D8.**
2. **Recette et script de mise en place** : `docs/avatars/assets.md` et `tools/dev/setup-avatars.ps1`, sur le modèle de
   `setup-render-test.ps1` : copie depuis l'exemple Mutable, empreinte SHA-1 de chaque fichier, vérification des
   manquants, dossiers ignorés par git.
3. **Retouches par script Python** (`unreal/Scripts/`) : morphoses sans le cou, morphoses temps réel, solveurs de
   cheveux, squelettes compatibles. Rejouables : une 2ᵉ exécution ne change rien.
4. **Objet Mutable `CO_Eudoria`** (D1) et, si D6 est accepté, l'essai couleurs.
5. **Catalogue généré depuis l'objet Mutable** : un script Python lit les options (après compilation) et remplit
   `tools/avatars/avatar-catalog-source.json` ; `build-avatar-catalog.ps1` fait le reste (2.2). Un test compare les deux.
6. **Règle R1** : extension de `NoBlueprintLogic` (liste blanche avec empreintes, liste fermée de nœuds) et ses « tests
   du test » (ADR-0010).
7. **Condition C4** (D7) et vérification du solveur de **chaque** coiffure (règle née de C7).
8. Bilan : tailles (dépôt, hors dépôt, empaqueté), documents, **point de contrôle du porteur**.

## 5. Tests (définition de « terminé »)

- `setup-avatars.ps1` sur un dossier vide : tout est en place ; relancé : rien ne change ; un fichier retiré ou modifié :
  **signalé**.
- Scripts Python rejoués deux fois : même résultat.
- Test Unreal : les options de `CO_Eudoria` sont exactement celles du catalogue du noyau (**échoue** si on en ajoute ou
  retire une).
- Test Unreal : chaque coiffure utilise un solveur autorisé.
- R1 : un graphe conforme passe ; un nœud interdit, un graphe d'événements non vide, un fichier d'Epic modifié ou
  disparu sont refusés.
- Morphoses : sommets du cou immobiles (mesure) ; planches de captures comparées à celles du prototype.
- Compilation d'Eudoria sans avertissement, les 47 tests Unreal existants passent, tests du noyau passent.

## 6. Risques

| Risque | Parade |
|---|---|
| Licence d'un fichier d'Epic copié dans le dépôt | D2 tranchée **avant** toute copie |
| Copier des fichiers d'un projet à l'autre casse des liens | garder les **mêmes chemins** (`/Game/MetaHumans/…`) ; contrôle des liens par script (déjà écrit en 1.7) |
| Mémoire à 16 Go (éditeur + compilation de Mutable) | une opération lourde à la fois ; mesures de RAM notées |
| Un plugin expérimental (`HairStrandsMutable`) change dans une mise à jour | version du moteur fixée ; C6 rejouée à chaque montée de version |
| Quota Git LFS gratuit (10 Gio) | seuls nos fichiers y vont ; taille mesurée et notée dans le bilan |

## 7. Ce que tu auras à faire

- Répondre à D1–D9.
- Peut-être une **connexion à ton compte Epic** dans l'éditeur (D4), si des visages supplémentaires la demandent.
- Regarder les planches de captures au point de contrôle final.

## 8. Commits prévus
1. `chore(avatars): list required MetaHuman and Mutable content`
2. `feat(tools): add avatar content setup script and recipe`
3. `feat(avatars): add editor scripts for identity morphs, hair solvers and skeletons`
4. `feat(avatars): add Eudoria customizable object`
5. `feat(avatars): generate the avatar catalog from the customizable object`
6. `test(editor): enforce rule R1 on animation blueprints`
7. `docs(avatars): sub-step 2.3 report`

## 9. Point de contrôle 1 (2026-12-04) : licence, fichiers, plugins

### 9.1 Licence (D2)
Vérifiée : **permis** (§ 3 ter). Notre copie `CO_Eudoria` ira dans le dépôt **privé** (LFS) ; le dépôt doit rester privé
(ligne ajoutée à l'ADR-0006).

### 9.2 Fichiers d'Epic nécessaires (hors du dépôt, ADR-0009)
Liste exacte : `tools/avatars/required-content.txt`, produite par `unreal/Scripts/list_avatar_dependencies.py`
(commandlet Python de l'éditeur, sans fenêtre ; **relancé : même liste**).

| Partie | Fichiers (paquets) | Taille |
|---|---|---|
| `MetaHumans/Common` (matériaux, textures partagées, rigs) | 152 | 140 Mo |
| `MetaHumans/Clothing` : dépendances dures | 79 | 222 Mo |
| `MetaHumans/Clothing` : 3 tenues que l'objet Mutable cite « en souple » (sweat, baskets, cargo) | 39 | 102 Mo |
| `MetaHumans/Head` (visage, coiffures afro et nattes) | 71 | 135 Mo |
| `MetaHumans/Body` + `Clipping_Meshes` | 13 | 31 Mo |
| Objet Mutable + instance (`Showcase/COs/MetaHuman`) | 2 | 0,1 Mo |
| **Total** | **356** | **629 Mo** |

Les 3 tenues « en souple » sont gardées par prudence : l'étape 4 dira si `CO_Eudoria` s'en sert, sinon elles sortiront
de la liste. **Laissés de côté** (autres références « en souple ») : aides visuelles de l'éditeur (gizmos de Control Rig),
modèles de MetaHuman Creator, mannequins d'Epic (déjà dans Eudoria depuis la 1.7). Plan initial : ~1,3 Go estimés → **629 Mo**.

### 9.3 Taille du dépôt et données dérivées (D4)
- **Dans le dépôt (LFS)** : `CO_Eudoria` et son instance, **~80 Ko** aujourd'hui (l'objet d'Epic fait 75 Ko).
- **Morphoses des visages** (une par visage, données dérivées) : ajoutées au maillage du visage **d'Epic**, donc **hors du
  dépôt**, recalculées par script (D3). Elles ne touchent pas le dépôt.
- **Visages fabriqués** (étape intermédiaire, depuis les préréglages d'Epic) : ~**400 Mo chacun** dans le prototype
  (qualité « cinéma ») → **~12 Go pour 29**, hors du dépôt (E: : 748 Go libres). On pourra n'en garder que le maillage.
- Données compilées de Mutable : `Saved/` et cache dérivé, **hors du dépôt**.
- **Mémoire dans le jeu avec 29 visages** : à mesurer à l'étape 4, quand les 29 morphoses existeront (comme prévu en D4).

### 9.4 Plugins (D8) — liste prouvée par les dépendances
| Plugin | État | Pourquoi | Proposition |
|---|---|---|---|
| **Mutable** (+ SkeletalMerging, DataValidation) | bêta | l'objet Mutable | activer |
| **HairStrands** (+ Niagara, GeometryCache, DeformerGraph, Dataflow, ComputeFramework) | stable | coiffures (grooms) | activer |
| **HairStrandsMutable** | **expérimental** | coiffures dans Mutable | activer (risque noté au § 6) |
| **RigLogic** | stable | visage MetaHuman (DNA) | activer |
| **FullBodyIK** (module PBIK) | dossier « Experimental » | un Control Rig de MetaHuman | activer |
| ControlRig, RigVM | stables | Control Rigs de MetaHuman | **déjà actifs** par défaut |
| **MetaHumanCharacter** (MetaHuman Creator) | bêta, **éditeur** | **fabriquer les 29 visages et le corps masculin** depuis les préréglages d'Epic (nos scripts) | **éditeur seulement** (question Q-A) |
| **GeometryScripting** | stable, éditeur | calcul des morphoses (nos scripts) | **éditeur seulement** (Q-A) |
| MutableClothing, MetaHumanCoreTech, DNACalib, AlembicHairImporter, SkeletalMeshModelingTools, ModelingToolsEditorMode | — | **aucune dépendance** ne les demande (actifs dans le prototype seulement) | **ne pas activer** |
| OpenXR | — | VR, sous-étape 2.6 | plus tard |

**Q-A — où fabriquer les visages ?** (a) **dans l'éditeur d'Eudoria**, avec MetaHumanCharacter et GeometryScripting
réservés à l'éditeur (`TargetAllowList: Editor`, jamais dans le client, comme la règle des outils de l'étape 10) ;
(b) dans un projet « atelier » à part, hors du dépôt. **Recommandation : (a)** — un seul projet, recette plus simple et
rejouable ; prix : MetaHumanCharacter amène beaucoup de plugins dans l'éditeur (LiveLink, ARKit…), donc plus de RAM à
l'ouverture (à mesurer).

### 9.5 Points nouveaux
1. **Source intacte** : les fichiers d'Epic du prototype ont été **retouchés** (morphoses, solveur, objet Mutable) et les
   copies d'origine n'ont pas été gardées durablement. La recette doit partir d'une copie **intacte** de l'exemple :
   **action du porteur** — créer un nouveau projet « Mutable Sample » depuis Fab (lanceur Epic, ~8 Go), par exemple dans
   `E:\Dev\Sources\MutableSample`. Rien n'est téléchargé par Claude.
2. **Deux corps (D5)** : l'exemple n'a qu'un **corps féminin**, et ses **vêtements sont ajustés à ce corps**. Le corps
   masculin viendra d'un préréglage masculin d'Epic (Bruce, Kelvin, Lorenzo… parmi les 29) fabriqué par MetaHuman Creator ;
   les vêtements devront être **réajustés** au corps masculin (Mutable sait déformer un maillage vers un autre corps :
   à essayer). C'est **le plus gros morceau de la 2.3** ; il aura son propre point de contrôle.
3. **Compte Epic** : la fabrication des visages et du corps (rig automatique, textures) passe par un **service en ligne
   d'Epic** → **connexion du porteur dans l'éditeur**, au moment de fabriquer les visages (étape 3/4). Le porteur sera
   prévenu juste avant.
4. **RAM** : la liste a été produite avec un éditeur sans fenêtre : **2,1 Go** au plus pour l'éditeur, **1,7 Go** de RAM
   libre au minimum (Chrome, Oculus, Discord ouverts ; Docker arrêté).

### 9.6 Questions au porteur
1. Valider la liste des fichiers (356 fichiers, 629 Mo, hors du dépôt).
2. Valider les plugins (§ 9.4) et **Q-A**.
3. Créer la copie intacte de l'exemple « Mutable Sample » (et dire où).

### 9.7 Réponses du porteur (2026-12-04) : point de contrôle 1 validé
1. **Liste des fichiers** (356 fichiers, 629 Mo, hors du dépôt) : **validée**, y compris les 3 tenues « en souple », à
   réexaminer à l'étape 4.
2. **Plugins du § 9.4 : validés.** **Q-A : (a)** — MetaHumanCharacter et GeometryScripting **réservés à l'éditeur**
   (`TargetAllowList: Editor`, jamais dans le client). **Mesurer la RAM de l'éditeur à l'ouverture, avant et après leur
   activation**, et la noter ici (§ 9.8).
3. **Copie intacte de l'exemple** : créée par le porteur dans `E:\Dev\Sources\MutableSample` ; il préviendra quand c'est
   fait. En attendant : avancer sur ce qui n'en dépend pas, sinon s'arrêter proprement.
4. **Prévenir le porteur avant toute étape qui demande sa connexion au compte Epic** ; s'arrêter au prochain point de
   contrôle.

### 9.8 Plugins activés : RAM de l'éditeur à l'ouverture (2026-12-04)
Mesure : éditeur d'Eudoria ouvert avec fenêtre (carte vide `/Engine/Maps/Entry`), relevé **30 s après la fin du
démarrage** (registre des assets écrit), puis fermeture normale ; 3 ouvertures avant et 3 après ; Chrome, Oculus,
Discord ouverts ; Docker arrêté. « Utilisée » = mémoire physique du processus ; « réservée » = mémoire privée.

| | Démarrage du moteur | Utilisée | Réservée | Pic utilisée | Pic réservée | RAM libre au plus bas |
|---|---|---|---|---|---|---|
| **Avant** (3 ouvertures) | 14,7 – 20,5 s | 3,02 – 3,09 Go | 4,25 – 4,36 Go | 3,33 – 3,34 Go | 4,43 – 4,55 Go | 1,20 – 1,38 Go |
| **Après** (3 ouvertures) | 15,1 – 24,6 s | 3,24 – 3,42 Go | 4,70 – 4,75 Go | 3,54 – 3,69 Go | 5,11 – 5,37 Go | 0,67 – 1,06 Go |
| **Écart** | ≈ +1 s | **≈ +0,25 Go** | **≈ +0,4 Go** | ≈ +0,25 Go | ≈ +0,75 Go | ≈ −0,4 Go |

Une première mesure « avant » (3,03 Go utilisés, 4,02 Go réservés) a été prise avec un autre critère de fin ; une
deuxième s'est terminée par un **arrêt brutal** de l'éditeur (fin forcée de la tâche de mesure ; aucun fichier ouvert ni
modifié) : toutes deux écartées. **Contenu d'Epic pas encore copié** : la RAM réelle de l'éditeur avec l'objet Mutable
et les visages sera mesurée aux étapes suivantes.

Avec les plugins, **2 avertissements nouveaux**, tous deux du moteur : style d'interface `MetaHumanAuthenticationMenu`
introuvable (MetaHuman Creator) et `LogTextureGraph: serialize Var v-1: NOT FOUND`. Les 20 « erreurs »
`LogAutomationTest: Condition failed` du journal sont présentes avant comme après (auto-tests du moteur au démarrage).
Compilation d'`EudoriaEditor` : réussie, 141 s (6 actions en parallèle au plus) ; **47 tests Unreal sur 47 réussis**
(noyau et base lancés pour les 7 tests d'intégration).

### 9.9 Avancement en attendant la copie intacte de l'exemple (2026-12-04)
- **Fait** : plugins activés (§ 9.8) ; **script de mise en place** `tools/dev/setup-avatars.ps1` (copie, empreintes
  SHA-1, `-Check`, `-WriteManifest`) et sa recette `docs/avatars/assets.md` ; **test** `tools/avatars/test-setup-avatars.ps1`
  sur un faux exemple : **12 cas sur 12** (dossier vide, relance sans changement, fichier retiré ou modifié signalé puis
  remis, source différente refusée, source incomplète refusée) ; tests de mutation du script : **5 sur 5** détectées.
- **Dépend de la copie intacte** (porteur) : écrire les empreintes (`-WriteManifest`), copier les 356 paquets, puis la
  suite (retouches par script, `CO_Eudoria`, visages).
- **Prochaine étape qui demandera la connexion du porteur à son compte Epic** : la fabrication des 29 visages et du corps
  masculin (MetaHuman Creator, service en ligne d'Epic). Elle vient **après** la copie et les retouches ; le porteur
  sera prévenu avant.


### 9.10 Avancement après la copie intacte (2026-12-04)
**Copie intacte vérifiée** (`E:\Dev\Sources\MutableSample`, créée par le porteur depuis le lanceur) : 2 097 fichiers, ni
`Saved/` ni `Intermediate/` (l'éditeur ne l'a jamais ouverte) ; tous les fichiers de `Content/` datés de la création
(20:58:42 → 21:00:36) ; seuls `MutableSample.uproject` et `Config/DefaultGame.ini` écrits ensuite (21:00:56, par le
lanceur), hors de la liste ; les **356 paquets** présents. Contrôle croisé avec le prototype : exactement **5 fichiers
différents**, tous des retouches connues de la 2.1. → empreintes écrites (`-WriteManifest`, 356 fichiers, 626,5 Mo),
copie (356 copiés), 2ᵉ passage (0 copié), `-Check` OK.

**Règle R1 (étape 6, ADR-0010)** — commit `test(editor): enforce rule R1…` :
- liste blanche `unreal/Config/EudoriaBlueprintWhitelist.txt` (texte, et non `.ini` comme l'exemple de l'ADR : ce n'est
  pas un réglage d'Unreal) : les **3 assets d'Epic** que l'avatar utilise (`ABP_Body_PostProcess`,
  `ABP_Face_PostProcess`, `CR_MetaHuman_HeadMovement_IK_Proc`) avec l'empreinte SHA-1 de l'exemple intact ; un asset
  listé modifié ou disparu fait échouer le test (avec l'indication de relancer `setup-avatars.ps1`) ;
- nos Animation Blueprints : parent C++ de nos modules, graphe d'événements vide, liste fermée de nœuds de pose,
  transitions = une lecture de variable C++ et une comparaison au plus ; tout autre Control Rig refusé, **y compris le
  nouveau type de Control Rig de la 5.8** (qui n'est plus un Blueprint : `ControlRigEditorAsset`) ;
- tests du test : `Eudoria.Editor.AnimBlueprintRuleR1` (un Animation Blueprint temporaire conforme passe ; 6 fautes
  injectées une à une sont toutes signalées : « Print String » dans le graphe d'événements, appel de fonction dans le
  graphe d'animation, 2ᵉ lecture de variable, 2ᵉ comparaison, calcul dans une transition, nœud de pose dans une machine
  à états ; un parent du moteur est refusé) et `Eudoria.Editor.BlueprintWhitelist` (fichier mal formé, asset disparu,
  empreinte changée ; sur les vrais assets d'Epic : refusés sans la liste, acceptés avec, refusés avec une mauvaise
  empreinte). Nouvelle dépendance du module d'éditeur : le module `AnimGraph` du moteur.
- **49 tests Unreal, 0 échec** (les 7 tests d'intégration sautés : noyau non lancé, leur code n'a pas changé).

**Retouches sans les visages (étape 3)** — `unreal/Scripts/retouch_avatar_content.py`, lancé par `setup-avatars.ps1` :
- état mesuré : sur les **5 coiffures** (« 6 » à l'origine : erreur corrigée le 2026-12-05), seule l'afro a un groupe en
  « Cosserat Rods » (avec simulation) : passée en « Angular Springs » ; les 4 autres l'étaient déjà (règle C7 : toutes les coiffures en « Angular Springs ») ;
- squelette du corps compatible avec celui du mannequin (animations de la 1.7) ;
- **découverte** : en enregistrant le squelette, le moteur y note un « maillage d'aperçu » choisi **au hasard**
  (2 versions différentes du fichier sur 4 lancements) ; corrigé en fixant cet aperçu au corps (fonction C++
  `UEudoriaAvatarEditorLibrary`, ce réglage étant inaccessible en Python) ; ensuite **3 lancements sur 3 identiques à
  l'octet près** depuis l'original ;
- d'où un **2ᵉ fichier d'empreintes**, `tools/avatars/retouched-content.sha1.json` (les 2 fichiers retouchés) :
  `setup-avatars.ps1` copie l'original, retouche quand il le faut, puis vérifie ; `-Check` vérifie l'état retouché ;
  `-WriteRetouchManifest` réenregistre après un changement du script. Test du script : **24 cas sur 24** (fausse
  retouche, sans Unreal), **5 mutations sur 5** détectées ;
- **pas reprises** : les morphoses sans le cou (il faut les visages, donc la connexion Epic) ; la compatibilité du
  squelette du visage avec les animations d'exemple du plugin MetaHumanCharacter (outil d'évaluation de la 2.1 ;
  ce plugin est réservé à l'éditeur, Q-A) — à revoir quand on animera le visage.

**`CO_Eudoria` (étape 4, sans les visages)** — `unreal/Scripts/make_customizable_object.py` :
- copie de l'objet Mutable d'Epic dans `/Game/Avatars/CO_Eudoria` (**premier asset d'Eudoria dans le dépôt**, Git LFS,
  verrouillable, **75 Ko**) ; morphoses temps réel activées (réglage de l'objet ; l'objet d'Epic reçoit la tête par un
  **paramètre** « Head », il n'a pas de nœud de maillage de visage : même configuration que celle validée en 2.1) ;
- 2ᵉ lancement : rien d'enregistré, fichier identique ; compilation Mutable réussie en **< 2 s** ;
- **12 paramètres** : `Body`, `Head` (maillages), `Hair` (`CornRows`, `Afro`), `Shirt`, `Trousers`, `Shoes` (`ON`/`OFF`)
  et, pour chaque vêtement, son maillage et son maillage de découpe. **Aucun paramètre de couleur** (ni peau, ni
  cheveux) : voir § 9.11.

**RAM libre au plus bas** (une opération lourde à la fois) :

| Opération | Durée | RAM libre au plus bas |
|---|---|---|
| Compilation d'`EudoriaEditor` (5 fois) | 44 – 213 s | 1,33 – 3,67 Go |
| Tests Unreal (éditeur seul / tous) | 25 – 63 s | 3,35 / 0,24 – 3,21 Go |
| Éditeur sans fenêtre : sonde, retouches (×6), `CO_Eudoria` (×3) | 20 – 46 s chacun | **0,17** – 3,56 Go |

Les valeurs sous 1 Go (0,17 ; 0,24 ; 0,46) ont été mesurées alors qu'un **client de jeu** (League of Legends + Riot,
~3 Go) avait été ouvert pendant la session ; chaque opération était déjà unitaire (un seul lancement de l'éditeur, pas
de lot plus petit possible) ; aucune n'a échoué.

### 9.11 Point de contrôle 2 — questions au porteur
1. **Essai couleurs (D6)** : l'objet d'Epic n'a **aucun paramètre de couleur**. Deux méthodes possibles :
   (a) **ajouter des paramètres de couleur dans `CO_Eudoria`** (nœuds Mutable) : les graphes Mutable ne sont **pas**
   modifiables par script (classes privées d'Epic) → modification **à la main dans l'éditeur**, ce qui contredit
   l'esprit « tout par script » (D3) mais reste un réglage d'asset, sans logique ;
   (b) **couleurs appliquées par le jeu** sur les matériaux générés (peau, cheveux) en C++, sans toucher à
   `CO_Eudoria` : 100 % texte et testable, mais code de jeu (l'acteur avatar, sous-étape suivante).
   **Recommandation : (b)**, essai court au moment de l'acteur avatar ; à trancher par le porteur.
2. **Connexion au compte Epic** : la suite de la 2.3 (fabrication des **29 visages** et du **corps masculin** avec
   MetaHuman Creator, puis les morphoses sans le cou) demande la **connexion du porteur** dans l'éditeur. C'est la
   prochaine étape ; le porteur dit quand il est disponible.
3. **Ce qui peut avancer sans connexion** : l'étape 5 (catalogue généré depuis `CO_Eudoria`) et l'étape 7 (test Unreal
   « chaque coiffure en Angular Springs »). Le catalogue dépend des options finales de l'objet (corps masculin), donc
   mieux après les visages.

### 9.12 Réponses du porteur (2026-12-05) : point de contrôle 2
1. **D6 : méthode (b).** Les couleurs de peau et de cheveux seront appliquées **en C++ par le jeu** sur les matériaux
   générés ; **essai court avec l'acteur avatar (2.4)**. `CO_Eudoria` **n'est pas modifié à la main**.
2. **Connexion Epic** : le porteur est présent ; il se connecte **lui-même** (Claude ne tape jamais ses identifiants).
   Avant son départ : fermer l'éditeur, le rouvrir et fabriquer **un visage de test de bout en bout** (rig et textures
   par le service d'Epic) pour vérifier que la connexion tient ; rapporter réussite, durée, taille sur disque, RAM libre
   au plus bas ; puis attendre son message de session autonome.

### 9.13 Session autonome n° 5 (2026-12-05, 01:20 → 05:45) : visages, morphoses, coiffures, corps masculins

**Vérification de la connexion (avant le départ du porteur)** : éditeur fermé puis rouvert, la connexion Epic tient (pas
de portail). Visage de test Ada : rig 30 s, textures 12 s, assemblage réussi (~5 min), RAM libre au plus bas 0,23 Go ;
mais une erreur Python levée par les messages d'Epic (« Cannot break link » dans 2 Control Rigs copiés) avait empêché
l'enregistrement → corrigé (ces messages sont notés comme avertissements ; le vrai contrôle est le dossier produit).

**RAM au départ** : 8,02 Go libres ; fermés normalement (sans forcer) : Discord (5 processus sur 6), Epic Games Launcher,
Roblox, Riot, OVRServer ; Docker n'était pas lancé ; `wsl --shutdown`. Restés ouverts car ils **refusent la fermeture
normale** (jamais forcés) : 1 processus Discord, `oculus-platform-runtime`, `OVRRedir`. Après : 7,94 Go libres.

**P1 — les 29 visages : faits** (`unreal/Scripts/build_faces.py`, éditeur complet, fermé entre deux lots) :

| Lot | Visages | Durée (lancement → fermeture) | Disque (atelier, cumul) | RAM libre départ / au plus bas | Remarques |
|---|---|---|---|---|---|
| 1 | Ada | 287 s | 797 Mo | 7,88 / 0,29 Go | 4 messages « Cannot break link » d'Epic, sans effet |
| 2 | Aera, Aoi, Asha | 737 s | 2 386 Mo | 7,62 / 0,22 Go | — |
| 3 | Bo, Bruce, Cameron, Celeste, (Dominic) | 1 152 s | 4 700 Mo | 9,17 / **0,00** Go | **manque de mémoire** au 5ᵉ visage (« Ran out of memory allocating 256 MiB… fichier de pagination insuffisant ») ; Dominic non enregistré, les 4 autres complets |
| 3 bis | Dominic, Etta, Grace | 616 s | 6 232 Mo | 8,32 / **0,00** Go | 1ʳᵉ nouvelle tentative, lot plus petit : réussie → lots de **2** ensuite |
| 4 | Isaiah, Jelena | 554 s | 7 219 Mo | 8,56 / 0,02 Go | — |
| 5 | Jorge, Kelvin | 368 s | 8 250 Mo | 8,44 / 0,00 Go | — |
| 6 | Lani, Lorenzo | 438 s | 9 347 Mo | 8,74 / 0,00 Go | — |
| 7 | Mateo, Mikel | **2 214 s** | 10 372 Mo | 9,02 / 0,00 Go | démarrage **bloqué 30 min** : le cache d'Unreal (Zen server, données sur E:) n'a pas répondu, Unreal l'a relancé seul (« waited for 1784.8 seconds ») ; travail réel 349 s |
| 8 | Omari, Orlando | 500 s | 11 486 Mo | 8,68 / 0,00 Go | — |
| 9 | Sook-ja, Sunita | 433 s | 12 494 Mo | 9,06 / 0,13 Go | — |
| 10 | Trey, Tuya | 478 s | 13 525 Mo | 8,86 / 0,32 Go | — |
| 11 | Victor, Vivian | 473 s | 14 523 Mo | 8,89 / 0,32 Go | — |
| 12 | Walter, Zuri | 443 s | 15 531 Mo | 8,75 / 0,33 Go | — |

- **29 visages sur 29**, aucun refus du service d'Epic ; par visage : rig 19–40 s, textures 12–15 s, assemblage
  65–190 s ; dossier `Built/<Nom>` 324–465 Mo + `Characters/MHC_<Nom>` ~110 Mo ; dossier commun 991 Mo.
  **Total sur E: : 15,5 Go** (hors dépôt, `unreal/Content/AvatarFaces/`, ignoré par git). C: : −0,7 Go sur la session (la baisse
  observée vient des données de l'application Claude, pas d'Unreal ; fichier d'échange sur E:).
- **16 Go de RAM** : chaque visage amène la mémoire libre près de 0 (l'éditeur grossit de visage en visage) ; au-delà
  de 3 visages par lancement, plantage. Avec 32 Go, des lots plus gros seront possibles.

**Règles du projet et atelier** : la fabrication copie des Control Rigs et Animation Blueprints d'Epic dans
`/Game/AvatarFaces/Built/Common` ; le test `NoBlueprintLogic` et le nouveau test des coiffures **sautent ce dossier**
(`EudoriaBlueprintRules::IsWorkshopContent`, testé : un nom voisin n'est pas sauté) → question 2 du § 9.14.

**P3 — test « chaque coiffure en Angular Springs » : fait** : `Eudoria.Editor.GroomSolvers` (5 coiffures d'Epic
vérifiées : afro, tresses, sourcils, cils, duvet — et non 6 comme écrit au § 9.10) et son test du test
`Eudoria.Editor.GroomSolversDetectsFault` (une coiffure en mémoire avec 2 solveurs interdits → 2 erreurs nommées).
**51 tests Unreal, 0 échec** ; compilation sans avertissement.

**P2 — morphoses sans le cou : faites, rejouables, mesurées** (`unreal/Scripts/make_identity_morphs.py`) :
- une morphose `ID_<Nom>` par visage, sur les 4 niveaux de détail, écrite sur une **copie** de la tête d'Epic
  (`/Game/AvatarFaces/Morphs/SKM_FaceIdentity`, 31 Mo avec les 29) : **le fichier d'Epic n'est pas modifié** (question 1) ;
- **découverte** : la règle du prototype (mouvement × (1 − poids du cou)) **déplaçait la couture** avec le corps : les
  92 sommets du bord bas du cou ont un poids de cou de 0,63 à 1,0 seulement. Ajout : une rampe douce de 0 sur la couture
  à 1 à 5 cm de celle-ci ;
- **mesure sur le fichier enregistré** (C++, `MeasureMorphTarget`, à partir des déplacements réellement stockés) :
  **couture (93 sommets rendus) : 0,0 mm** et sommets « cou pur » : 0,0 mm, pour **les 29 visages × 4 niveaux** ;
  visage : jusqu'à 60,8 mm (Jorge) ; Ada : 1,9 mm seulement (la tête de l'exemple d'Epic est **pratiquement Ada**) ;
- **test du test** : une morphose de contrôle (tout de +1 cm) sur une copie jetable → la mesure voit bien 10 mm sur la
  couture et le cou ; copie supprimée ;
- **rejouable** : 2ᵉ exécution → mesures identiques pour les 29 visages (178 s et 232 s ; RAM au plus bas 0,32 Go).

**Planches** (`unreal/Scripts/capture_avatar_boards.py` + `tools/avatars/compose-board.ps1` ; hors dépôt, dans
`unreal/Saved/AvatarBoards/`) :
- `morphs/comparaison-prototype.jpg` : **même disposition que la planche du prototype**
  (`E:\Dev\Proto\AvatarEval\Saved\P3\P3_melanges_3_visages.jpg`) : Ada, Vivian, Kelvin, Lorenzo à 100 % et les 5 mêmes
  mélanges. Les identités se lisent comme dans le prototype ; différences : tête nue (pas de tresses ni de sweat),
  éclairage de studio, et cou fixe ;
- `morphs/29-visages-face.jpg` (fabriqué par Epic / morphose 100 %) et `morphs/29-visages-profil.jpg` (couture du cou) ;
- 128 captures en 222 s, aucune manquée.

**P4 — corps masculin : captures et mesures préparées, choix NON fait** (décision du porteur) :
- `bodies/tous-les-corps.jpg` (les 29) et `bodies/candidats-masculins.jpg` (17 candidats, face et profil) ;
  mesures : `bodies/measure_bodies.json` (`unreal/Scripts/measure_bodies.py`) ;
- **découvertes** :
  1. les corps fabriqués sont **taillés sous les vêtements par défaut d'Epic** (t-shirt, short) : 23 780 sommets contre
     30 455 pour le corps de l'exemple, et ils s'arrêtent au col → **aucun n'est utilisable tel quel** ; le corps choisi
     devra être refabriqué **sans ces vêtements** (dans notre copie du personnage) ;
  2. l'avatar garde la **tête de l'exemple** (qui porte les morphoses) : son cou est fixe ; le corps masculin devra donc
     être **réajusté au cou** à cette couture. L'écart de **forme** de la couture (tête fabriquée contre tête de base,
     sommet par sommet, décalage moyen retiré car le squelette l'absorbe) mesure l'ampleur de ce réajustement ;
- candidats masculins (identifiés à vue, **à confirmer**), triés par écart de forme du cou (moyen / max, mm) :

| Candidat | Taille (cm) | Largeur bras compris (cm) | Écart du cou moyen / max (mm) |
|---|---|---|---|
| Lani | 163,9 | 100,4 | 10,0 / 20,5 |
| Walter | 178,3 | 102,9 | 10,3 / 19,5 |
| **Lorenzo** | 184,1 | 108,5 | 12,4 / 23,4 |
| Mateo | 188,5 | 113,0 | 16,1 / 22,9 |
| Mikel | 182,4 | 113,6 | 16,2 / 25,8 |
| Aoi | 178,8 | 109,7 | 18,1 / 27,4 |
| Trey | 185,7 | 113,3 | 18,5 / 24,2 |
| Kelvin | 180,2 | 107,1 | 22,4 / 31,3 |
| Cameron | 185,9 | 114,4 | 22,5 / 35,3 |
| Isaiah | 184,2 | 113,1 | 23,8 / 31,5 |
| Victor | 187,9 | 115,2 | 26,3 / 33,4 |
| Orlando | 189,8 | 114,6 | 31,5 / 42,5 |
| Omari | 184,8 | 114,2 | 33,5 / 46,5 |
| Dominic | 178,2 | 114,6 | 35,2 / 44,3 |
| Bo | 181,3 | 113,1 | 42,5 / 52,2 |
| Bruce | 194,2 | 121,9 | 43,3 / 52,9 |
| Jorge | 186,7 | 121,1 | 55,0 / 71,4 |

  (Corps féminin de l'exemple : 172,7 cm, 102,1 cm. Les tailles incluent la tête de chaque MetaHuman.)
- **recommandation technique (pas une décision)** : **Lorenzo** — un des plus petits écarts de cou (12 mm), taille et
  carrure moyennes d'homme (184 cm, 108 cm), donc un réajustement modéré des vêtements féminins existants ; déjà utilisé
  comme visage masculin dans le prototype. Alternatives : **Walter** (cou le plus proche et carrure la plus proche du
  corps féminin, mais silhouette plus âgée) ; **Lani** (cou proche mais 164 cm). À éviter techniquement : Jorge, Bruce,
  Bo (cou et carrure très éloignés).
- le **réajustement des vêtements attend son point de contrôle** (non commencé).

**Autres constats** : la coiffure fabriquée de **Mateo** pend jusqu'au sol sur les captures (simulation du groom
fabriqué dans l'atelier ; ces coiffures ne sont pas utilisées par le jeu) ; le service Zen bloqué une fois (lot 7).

### 9.14 Point de contrôle 3 — questions au porteur
1. **Où vivent les morphoses** (aujourd'hui : copie de la tête d'Epic dans l'atelier, hors dépôt, 31 Mo) ?
   (a) retouche du fichier d'Epic par `setup-avatars.ps1` (mais elle dépend des visages fabriqués sur le PC, donc pas
   d'empreinte fixe possible) ; (b) **notre propre tête** `/Game/Avatars/SKM_FaceIdentity` dans le dépôt (LFS, ~31 Mo),
   paramètre `Head` de `CO_Eudoria` ; (c) rester hors dépôt et refaire les morphoses sur chaque PC (29 visages = ~1 h 30
   et la connexion Epic). Recommandation : **(b)**.
2. **Dossier atelier sauté par les vérifications** (`/Game/AvatarFaces`, R1 et coiffures) : d'accord ?
3. **Corps masculin** : ton choix parmi les candidats (recommandation technique : Lorenzo) ; puis d'accord pour le
   **refabriquer sans les vêtements par défaut** dans notre copie, et pour un **réajustement au cou** de la tête de base
   (même méthode que les vêtements) ?
4. **Rampe de 5 cm** au-dessus de la couture du cou : le rendu des planches te convient-il ?
5. Pour info : le blocage de 30 min du service Zen (cache d'Unreal) ; je ne change pas sa configuration sans ton accord.
