# Plan — Sous-étape 2.3 : le contenu avatar dans Eudoria

- **Statut :** ✅ **Validé par le porteur le 2026-12-04** (décisions au § 3 bis) ; **en cours** : étape 1 (point de contrôle 1).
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
| D6 | **Oui** : teinte de peau et couleur des cheveux, **si l'essai court réussit** (contrat 1.6.0) |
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
