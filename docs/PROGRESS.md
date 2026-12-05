# EUDORIA — Suivi d'avancement

> À mettre à jour à la fin de chaque session.

**Dernière mise à jour :** 2026-12-05 (fin de la session autonome n° 5)
**Étape en cours :** étape 2 — Création et personnalisation des avatars (branche `etape-02-avatars`) ; sous-étape 2.1 (évaluation) : plan ✅ validé ; phase R faite ; **évaluation terminée** (phases R, P, M ; corrections du point de contrôle P faites) ; **terminée, ADR-0009 et ADR-0010 acceptés le 2026-12-03** ; sous-étape 2.2 : ✅ **validée le 2026-12-04** ; sous-étape 2.3 : plan ✅ validé le 2026-12-04, **en cours** : point de contrôle 1 ✅ validé ; plugins activés (+0,25 Go pour l'éditeur) ; contenu d'Epic en place (copie intacte vérifiée) ; règle R1, retouches sans les visages et `CO_Eudoria` faits ; point de contrôle 2 répondu (2026-12-05) ; **29 visages fabriqués**, morphoses sans le cou, test des coiffures ; **point de contrôle 3 : en attente du porteur** (emplacement des morphoses, corps masculin)
**Phase 0 :** 🟢 validée par le porteur le 2026-11-24 (sur `main`).

## 🌙 Session autonome n° 5 (2026-12-05, 01:20 → 05:45) — résumé
Détail complet, mesures lot par lot et questions : **plan 2.3 § 9.13 et § 9.14**.

**Fait**
- **P1 : les 29 visages fabriqués** (MetaHuman Creator, rig et textures par le service d'Epic, connexion tenue toute la
  nuit) : 12 lancements de l'éditeur (fermé entre deux lots), **15,5 Go sur E:** hors dépôt (`unreal/Content/AvatarFaces/`).
- **P2 : morphoses d'identité sans le cou** pour les 29 visages, par script rejouable (2ᵉ passage : mesures identiques),
  et planches comparées à celle du prototype.
- **P3 : test Unreal « chaque coiffure en Angular Springs »** et son test du test ; **51 tests Unreal, 0 échec**,
  compilation sans avertissement.
- **P4 : captures et mesures des 17 corps masculins candidats**, avec recommandation technique. **Aucun choix fait.**
- Commits poussés sur `etape-02-avatars` toutes les ~30 min.

**Résultats clés**
- **Couture du cou immobile, mesurée sur le fichier enregistré** : 0,0 mm sur les 29 visages × 4 niveaux de détail
  (visages : jusqu'à 61 mm de différence). La méthode du prototype **déplaçait la couture** (poids du cou de 0,63 à 1,0
  au bord) : corrigé par une rampe de 5 cm.
- Les morphoses sont sur une **copie** de la tête d'Epic (31 Mo), jamais sur le fichier d'Epic.
- **Corps fabriqués taillés sous les vêtements par défaut d'Epic** (ils s'arrêtent au col) : le corps masculin choisi
  devra être refabriqué sans ces vêtements, puis réajusté au cou de la tête de base.
- **16 Go de RAM** : au plus 2–3 visages par lancement ; RAM libre au plus bas 0,00–0,33 Go à chaque lot.

**Problèmes**
- Lot 3 (5 visages) : **manque de mémoire** au 5ᵉ visage (« fichier de pagination insuffisant ») ; 1ʳᵉ nouvelle tentative
  avec un lot plus petit réussie, puis lots de 2. Rien de perdu.
- Lot 7 : démarrage **bloqué 30 min** par le service de cache d'Unreal (Zen server), relancé seul par Unreal.
- Processus qui refusent la fermeture normale (laissés ouverts, jamais forcés) : 1 Discord, `oculus-platform-runtime`,
  `OVRRedir`.
- Coiffure fabriquée de Mateo qui pend jusqu'au sol sur les captures (atelier seulement, non utilisée par le jeu).

**Ce qui t'attend**
- **À regarder** (dans `unreal/Saved/AvatarBoards/`, sur ce PC) :
  `morphs/comparaison-prototype.jpg` (à comparer à `E:\Dev\Proto\AvatarEval\Saved\P3\P3_melanges_3_visages.jpg`),
  `morphs/29-visages-face.jpg`, `morphs/29-visages-profil.jpg`, `bodies/candidats-masculins.jpg`,
  `bodies/tous-les-corps.jpg`.
- **À décider (point de contrôle 3, plan § 9.14)** :
  1. où vivent les morphoses (recommandation : notre propre tête dans le dépôt, LFS, ~31 Mo) ;
  2. dossier atelier `/Game/AvatarFaces` sauté par les vérifications R1 et coiffures : d'accord ?
  3. **corps masculin** : ton choix (recommandation technique : **Lorenzo** ; alternatives Walter, Lani), puis accord pour
     le refabriquer sans vêtements et le réajuster au cou ; confirmer aussi la liste des 17 candidats masculins (à vue) ;
  4. rampe de 5 cm au-dessus de la couture : rendu acceptable ?
- Le **réajustement des vêtements** attend son point de contrôle (non commencé).

## ✅ Décisions du porteur (2026-12-04)
- **Test au casque de la version n° 6** : la caméra n'est plus dans le corps ✅. Reste : le personnage **flotte au-dessus
  du sol** (yeux calés sur la hauteur du casque) → ajouté à la **2.6** (ADR-0008, ROADMAP) : adapter le corps à la taille
  du joueur et/ou garder les pieds au sol (IK du bassin et des pieds).
- **Sous-étape 2.2 validée.**
- **`docs/pilotage/`** : fichier d'identité du chat de pilotage, ajouté par le porteur et commité tel quel ; réservé au
  chat de pilotage, Claude Code ne le modifie pas (règle ajoutée à CLAUDE.md).
- **Comptes de test supprimés de la base locale** (2026-12-04) : **203 comptes** (mesure de la 1.4 du 2026-11-30 :
  180 `new…`, 20 `warm…`, 2 `known-…` ; 2.2 : 1 `real22…`), avec leurs **2 sessions** et **1 avatar**. Puis, à la demande
  du porteur, les **356 autres comptes de test** (2026-11-24 → 28 : `n-…`, `t-…`, `w-…`, `lim-…`, `ue-…`…) avec leurs
  **34 sessions**. **Reste : le seul compte personnel du porteur** (et ses 4 sessions).
- **Mesures de durée de la 1.4 : critère jugé tenu**, sujet clos (plan 1.4, § 15).
- **Passage à 32 Go de RAM : commandés par le porteur, livraison prévue vers Noël 2026** (~2026-12-25). **Juste après** :
  (1) retirer la limite de compilations parallèles (`%APPDATA%\Unreal Engine\UnrealBuildTool\BuildConfiguration.xml` :
  `MaxParallelActions`, `MemoryPerActionBytes`) ; (2) relever la mémoire de WSL (`%USERPROFILE%\.wslconfig`, 4 → 32 Go
  ou moins selon l'usage) ; (3) **campagne 2** de mesures de rendu (Lumen logiciel **et** matériel, `docs/perf/README.md`) ;
  (4) **refaire les mesures des avatars** (critère E3, RAM libre, leviers D3).
- **D4 précisé (2026-12-04)** : on garde **les 29 visages**, même si c'est plus lent ou plus lourd avec 16 Go. D'ici aux
  32 Go, si la mémoire coince (éditeur, compilation de Mutable) : **ne pas réduire le nombre de visages**, travailler
  **par lots** (quelques visages à la fois, éditeur fermé entre deux lots) et **noter les mesures de RAM**.
- **Plan 2.3 validé** : D1/D2 copie `CO_Eudoria` dans le dépôt (LFS) après vérification de la licence Fab ; D3, D7, D8
  recommandations ; D4 29 visages hors du dépôt (8 s'ils doivent y entrer), mémoire à mesurer ; D5 deux corps ; D6
  peau et cheveux si l'essai réussit ; D9 catalogue `eudoria-avatar-2` avec conversion. Détail : plan 2.3 § 3 bis.

### Session autonome n° 4 (2026-12-03 → 04) — résumé (historique)
**Fait** : décisions enregistrées ; vue VR corrigée (version n° 6) ; **sous-étape 2.2 réalisée** (471 tests réussis,
37 mutations sur 37 détectées, lancement réel réussi ; bilan : `docs/plans/etape-02-2.md` § 10) ; plan 2.3 proposé.

**À tester en premier (porteur)** : la version n° 6 **au casque** (procédure « Test au casque ») ; la correction n'a été
vérifiée qu'en mode VR simulé.

**À décider (porteur)** :
1. Valider la 2.2.
2. Plan 2.3 (`docs/plans/etape-02-3.md`) : décisions D1 à D9 ; D4 demande une connexion à ton compte Epic.
3. Comptes de test de la base locale : environ 200 laissés par la mesure de la 1.4 du 2026-11-30 (`new…`, `warm…`,
   `known-…`), jamais signalés avant cette session, et un de la 2.2 (`real22…`). Rien n'a été supprimé.
4. Projet commun pour le code partagé entre modules du noyau (bilan 2.2, point 8) : pas urgent.
5. Toujours en attente : mesures de durée de la 1.4 (D6) ; critère E3 et leviers (D3).

**Prochaine étape exacte** (mise à jour le 2026-12-05) : sous-étape 2.3 **en cours** — **point de contrôle 3** (plan 2.3 § 9.14) ; voir
« Prochaine étape exacte » en fin de fichier.

## ✅ Décisions du porteur (2026-12-03)
- **ADR-0009** (avatars) et **ADR-0010** (règle R1) : **acceptés** ; conditions ouvertes suivies en 2.3 à 2.7.
- **Assets MetaHuman** : hors du dépôt, avec recette et script ; nos assets en LFS.
- **Plan 2.2 validé** (Q1 à Q6 selon les recommandations) ; découpage 2.2–2.7 validé dans son principe ; ordre 2.5 / 2.6
  plus tard.
- **En attente** : critère E3 et leviers (D3) ; *(mesures de durée de la 1.4 : tranchées le 2026-12-04)*.
- **Test au casque fait (2026-12-03)** : tout fonctionne, sauf la caméra **dans le corps** en regardant vers le bas.

## 🔶 Bilan de la sous-étape 2.1 — évaluation des avatars (2026-11-30 ; décisions prises le 2026-12-03 ci-dessus)

**En une phrase** : MetaHuman + Mutable fonctionne **dans le jeu** (personnalisation, mélange de visages à 100 %,
première personne, marche / course, sauvegarde en texte), en version empaquetée ; avec 10 avatars, le critère E3
est tenu en images/s (62 au pire et 45 pour le 1 % le plus lent avec les cheveux simulés, de justesse ; 72 / 52 sans
simulation), **mais pas toujours la RAM libre** (1,0 Go au minimum dans la mesure « cheveux simulés », seuil 2 Go,
16 Go de RAM) ; reste le test au casque et tes décisions.

**1. Essayer (≈ 15 min)** — version empaquetée n° 5, procédure plus bas (« Point de contrôle P » et « Test au casque ») :
mélange de visages (une ligne au maximum = 100 %), coupe afro **avec cheveux simulés**, cou et sweat avec Kelvin ou
Lorenzo à 100 %, marche / course à la première personne (regarder ses pieds), mains au repos, puis **le casque**
(ensemble).

**2. Décider (par ordre d'importance)**
| # | Décision | Où lire | Ma proposition (tu décides) |
|---|---|---|---|
| D1 | **Accepter l'ADR-0009** (MetaHuman + Mutable + mélange de visages, compromis E en repli) | `docs/decisions/0009-avatars.md` | Accepter, avec les conditions ouvertes ci-dessous suivies en 2.3–2.7 |
| D2 | **Accepter l'ADR-0010** (règle R1 pour les Animation Blueprints, liste blanche des assets d'Epic) | `docs/decisions/0010-animation-blueprints.md` | R1 |
| D3 | Critère E3 et leviers : lesquels garder (biais de LOD 1, URO, cartes au loin) | `docs/perf/2026-11-30-2.1-leviers-16go.md` | à discuter (chiffres seulement) |
| D4 | Condition **C4** ouverte : au LOD le plus bas, le visage redevient Ada | plan § 13.12 | à creuser en 2.3 (ou interdire ce LOD) |
| D5 | Où vivront les assets MetaHuman (dépôt LFS ou hors dépôt avec recette) | ADR-0009 | hors dépôt + recette, nos assets en LFS |
| D6 | Mesures de durée de la 1.4 : critère « < 1 ms » jugé tenu ou non | `docs/plans/etape-01-4.md` fin § 15 | — |
| D7 | Découpage du reste de l'étape 2 et **plan de la 2.2** | plan 2.1 § 14 ; `docs/plans/etape-02-2.md` (questions Q1–Q6) | valider après D1, D2 |

**3. Résultats clés** (détail : plan 2.1 § 13.7–13.13)
- Mélange de visages **dans le jeu** par morphoses temps réel de Mutable, total toujours 100 %, sans le cou (plus de
  col déchiré) ; expressions en mouvement ✅ ; cheveux longs suivent le visage ✅ ; LOD 0–2 ✅, LOD 3 ⚠️.
- Afro « explosée » : **cause trouvée** (solveur de cheveux « Cosserat Rods » de l'exemple d'Epic, même sans
  Mutable) → solveur « Angular Springs », cheveux de nouveau simulés.
- Performances (16 Go, Haute) : 10 avatars **62–72 i/s** (cheveux simulés / non), 25 avatars de 3 à 40 m **54–56**,
  30 avatars **53** ; limite = fil de rendu du processeur.
- Mode VR prêt (OpenXR, Meta Horizon Link) mais **non testé au casque**.
- Incidents de la session : une série de mesures faussée par un jeu resté ouvert (écartée et refaite) ; deux
  mesures sans profil CSV (fichier verrouillé à la fermeture du jeu).

## 🟢 Bilan de l'étape 1 — Identité numérique (validée le 2026-11-28)

**Livré** (branche `etape-01-identite`, fusionnée dans `main`, tag `etape-1`) :
- **Noyau .NET 10** (monolithe modulaire, PostgreSQL 18 en Docker, migrations versionnées), contrat OpenAPI core-v1
  **1.4.0** écrit avant le code : inscription (pseudo public unique, Argon2id 64 Mio/3 passes, mots de passe courants
  refusés), connexion, jetons d'accès ES256 15 min (`eudoria-access+jwt`) et de renouvellement rotatifs révocables,
  profil, changement de mot de passe, « tout déconnecter », limitation des tentatives, HTTPS en local.
- **Ticket d'entrée des mondes** (ADR-0007) : JWT ES256 60 s, usage unique, clé distincte publiée en JWKS ; vérifié
  hors ligne par un vérificateur tiers .NET et par le vérificateur C++ d'`EudoriaCore` (mêmes verdicts sur 50 jeux
  d'essai).
- **Client Unreal 5.8** (C++, aucune logique Blueprint, vérifié par test) : écrans « Se connecter », « Créer un compte »,
  « Bienvenue » ; session en mémoire avec renouvellement unique ; demande de ticket d'entrée.
- **Scène de test de rendu** (1.7) : troisième personne en C++, Lumen + Nanite, 13 assets Megascans hors dépôt (recette
  et scripts de mise en place), carte construite par script, parcours de mesure, version empaquetée ; **qualité Haute
  fluide sur le poste (116 i/s au pire en 1920 × 1080, 16 Go)** ; ADR-0003 validé sur le poste.
- **Décisions** : ADR-0001 à 0008 « Accepté » (dont ADR-0007 ticket d'entrée, ADR-0008 caméra à la première personne).
- **Qualité** : 364 tests .NET et 47 tests Unreal passent ; compilations sans avertissement dans notre code ; tests de
  mutation à chaque sous-étape ; procédure de lancement écrite (`docs/SETUP.md`, scripts `tools/dev/`).

**Dettes et points ouverts reportés** :

| Sujet | Reporté à | Origine |
|---|---|---|
| ~~Animation Blueprints / Control Rig : préciser la règle~~ — **clos** (règle R1, ADR-0010, 2026-12-03) | Clos | ADR-0003, ADR-0008 |
| Évaluation de MetaHuman : vue de son propre corps à la 1re personne, coût, IK du corps entier en VR, licence, taille LFS | Étape 2 | ROADMAP, ADR-0008 |
| ~~Nom d'affichage libre distinct du pseudo~~ — **abandonné** (décision du porteur, 2026-11-28 : le nom affiché est le pseudo) | Clos | 1.2 |
| Identité visuelle et ergonomie des écrans (contraste) ; Widget Blueprints pour la mise en page à reconsidérer | Chantier transverse, au plus tard étape 2 | 1.5 |
| Passage à **32 Go de RAM** (**livraison prévue vers Noël 2026**), puis : limite de compilations parallèles retirée, mémoire de WSL relevée, **campagne 2** de mesures (Lumen logiciel **et matériel**, même scène), mesures des avatars refaites | Vers le 2026-12-25 | 1.7, 2.1 |
| Compilation d'Unreal depuis les sources (serveurs dédiés) ; brancher le vérificateur de tickets dans `PreLogin` | Étape 3 | ADR-0004, 1.6 |
| Confort en VR : téléportation ou déplacement continu, rotation par crans ; pose de la tête/des mains en réseau | Étape 4 | ADR-0008 |
| Réactiver `AndroidFileServer` (jeton hors dépôt) ; test d'export Quest/Android | Fin d'étape 4 | 1.5, ADR-0003 |
| Compteurs d'échecs de connexion en mémoire → stockage partagé ; en-têtes de proxy (`ForwardedHeaders`) | Étape 6 (hébergement) | 1.4 |
| Délai de grâce du renouvellement (réseau instable, mobile/VR) | Avec les clients mobile/VR | 1.3 |
| Nettoyage des jetons de renouvellement expirés ; course déconnexion / renouvellement (théorique) | À planifier | 1.3 |
| Double authentification, vérification d'e-mail, mot de passe oublié, suppression RGPD, « Have I Been Pwned » | Avant toute ouverture publique | ROADMAP étape 1 |
| Seconde sauvegarde indépendante du dépôt (disque externe, ADR-0006) | À faire par le porteur | Phase 0 |
| Docker Desktop se fige parfois (2026-11-26, 2026-11-28 ; relancé sans perte) : envisager de couper le mode « économie de ressources » | Décision du porteur | 1.6, fin d'étape 1 |
| Nettoyages possibles : cache Fab `E:\Dev\FabCache` (8,4 Go), ancien enregistrement Fab `….item.bak`, `E:\Dev\Perf` (essais) | Décision du porteur | 1.7 |

## ✅ Fait (Phase 0)
- Git installé (2.56.1, avec Git LFS 3.8.1), dépôt initialisé sur `main`.
- `docs/ROADMAP.md` : étapes 0 à 10 ; étape 1 détaillée (client Unreal minimal) ; étape 2 commence par l'évaluation de MetaHuman ; étape 3 a pour prérequis le passage à 32 Go de RAM et la compilation d'Unreal depuis les sources.
- `docs/ARCHITECTURE.md` (révision 2) : noyau .NET / mondes en serveurs dédiés Unreal (plugins Game Feature) / clients Unreal ; schémas Mermaid ; structure du dépôt.
- **ADR 0001 à 0005 validés (« Accepté ») le 2026-11-24** :
  - ADR-0001 — Noyau : C# / ASP.NET Core (.NET 10 LTS), contrats OpenAPI d'abord
  - ADR-0002 — Base de données : PostgreSQL
  - ADR-0003 — Client : Unreal Engine 5.8.x (C++, Blueprints minimaux, Python, qualité par plateforme)
  - ADR-0004 — Réseau : réplication native + serveurs dédiés, mondes en plugins Game Feature
  - ADR-0005 — Fichiers binaires : Git LFS + verrouillage
- ADR-0006 — Hébergement du dépôt distant : rédigé (« Proposé »), recommandation GitHub privé après test du verrouillage LFS, alternative Azure DevOps.
- `CLAUDE.md` : sections « Stack technique », « Structure du dépôt » et « Environnement » à jour (règle « tout sur E: », limitation des compilations parallèles d'Unreal tant que le poste a 16 Go).
- `.gitignore` et `.gitattributes` adaptés à Unreal ; `docs/SETUP.md` (outils, tailles, répartition C:/E:).
- Unreal Engine **5.8.4** installé par le porteur dans `E:\Epic Games\UE_5.8` — détecté et vérifié (29,8 Go).
- **Nettoyage** : bibliothèque Fab supprimée (`%LOCALAPPDATA%\Temp\FabLibrary`, 6,1 Go) à la demande du porteur → C: passé de 50 à 56 Go libres.

- **ADR-0006 accepté** : GitHub, dépôt privé `julien03000/Eudoria` ; remote `origin` configuré ; Git LFS activé dans le dépôt (`git lfs install --local`).
- `CLAUDE.md` : règles d'authentification GitHub (jamais de jeton dans un fichier) et **push sur GitHub en fin de session**.
- **Visual Studio 2026 Community 18.12.1** installé sur E: (composants : `tools/vs/eudoria.vsconfig`) — C: 7,5 Go, E: 8,2 Go.
- **Docker Desktop** installé sur E: (programme + données WSL) — C: 0,6 Go, E: 3,2 Go ; mémoire WSL limitée à 4 Go (`.wslconfig`).
- Vérifié : VS détecté à `E:\Dev\VisualStudio\2026\Community`, MSVC 14.52, Windows SDK 10.0.26100, .NET SDK 11.0.100 + runtime .NET 10.0.15.

- **`main` envoyé sur GitHub** (`https://github.com/julien03000/Eudoria`, suivi de `origin/main`). Authentification par Git Credential Manager, faite par le porteur dans le navigateur ; aucun jeton dans un fichier.
- **Verrouillage LFS testé avec succès sur GitHub** : fichier `.uasset` en lecture seule tant qu'il n'est pas verrouillé, `git lfs lock` / `locks` / `locks --verify` / `unlock` fonctionnels. Fichier de test supprimé ensuite (il reste dans l'historique, 2 Ko en LFS).

- PC redémarré ; licence Docker acceptée par le porteur. **Docker testé** : client et serveur 29.9.3, `docker run --rm hello-world` réussi ; distribution `docker-desktop` en WSL 2 ; données dans `E:\Dev\Docker\Data` (1,5 Go). C: : 68,8 Go libres après redémarrage.

## 🟡 En cours
- Étape 1 démarrée sur `etape-01-identite`.
- **Sous-étape 1.7 ✅ validée par le porteur le 2026-11-28** ; partie C (détail et écarts :
  `docs/plans/etape-01-7.md` § 17) :
  - parcours de mesure dans le jeu (F8 ou `-EudoriaBenchmark`), version empaquetée « Development »
    (`tools/dev/package-client.ps1`, E:\Dev\Builds\Eudoria, ~3 min), `tools/dev/measure-render.ps1` ;
  - **campagne 1 (16 Go)**, plein écran 1920 × 1080 : **Haute 116 i/s au pire** (moyenne 129), 1 % les plus lentes
    ≥ 84, 99e centile ≤ 11,4 ms, aucune saccade, 3,2 Go de mémoire vidéo, ≥ 4 Go de RAM libre → **tous les seuils
    tenus, large marge** ; limite = processeur (GPU ~6 ms). Épique 81, Moyenne 140, Cinématique 36 i/s.
    `docs/perf/2026-11-28-1.7-rendu-16go.md` ; **ADR-0003 : section « Validation » ajoutée** ; critère de la ROADMAP
    « fluide en Haute » **coché** (10 sur 11) ;
  - défauts trouvés et corrigés en route : temps « Draw » faux (→ profil CSV), chauffe trop courte (compilation des
    états graphiques ~40 s), deux échecs d'empaquetage (fonctions réservées à l'éditeur dans un test), plusieurs défauts
    du script de mesure, **lecture de la liste des niveaux coupée à la première virgule** (campagne faite en deux
    lancements, mêmes conditions) ;
  - **Lumen matériel : reporté par le porteur à la campagne 2** (après le passage à 32 Go : une seule version
    empaquetée, mesures en Lumen logiciel et matériel ; `docs/perf/README.md`) ; `ProfileGPU` non dépouillé ;
  - campagne menée avec des programmes ouverts (Chrome, Discord, Spotify, Steam, Epic, Docker), noté dans les résultats.
- **Sous-étape 1.7 — partie B ✅ faite (2026-11-27)**, essai du porteur : « rendu très réaliste, déplacements,
  animations et shaders OK » (détail et écarts : `docs/plans/etape-01-7.md` § 16) :
  - personnage à la troisième personne en C++ (marche 300 / course 600 cm/s = vitesses des animations), animation en
    nœud unique pilotée par le C++ (aucune Animation Blueprint), touches construites en C++ (ZQSD, flèches, souris,
    manette) ; bouton « Entrer dans la scène de test » sur « Bienvenue » ; menu Échap (Reprendre, Retour à l'accueil,
    Se déconnecter) ; carte construite par script (graine fixe) ; Lumen et Nanite écrits dans `DefaultEngine.ini` ;
  - **45 tests Unreal passent** (7 nouveaux `Eudoria.RenderTest.*`), dont les 4 d'intégration avec le noyau ;
    3 mutations détectées ; 0 avertissement dans notre code ;
  - défauts trouvés et corrigés : **maillages scannés « ouverts » invisibles de dos** (la falaise entière, puis
    quelques rochers signalés par le porteur) → chaque maillage est **mesuré** (`fab_mesh_geometry.py`) et placé selon
    son type : bord enfoui, ou dos contre un **mur invisible** de la zone de jeu (67 × 61 m), sans matériau « deux
    faces » (demande du porteur) ; fougère dessinée avec un matériau par défaut (réglage « utilisé avec Nanite »
    manquant) ; avertissement d'interface au démarrage ;
  - **décision du porteur : ADR-0008 « Caméra et corps du joueur » (Accepté)** — première personne sur PC comme en VR,
    corps visible (tête masquée pour le joueur seul, ombre comprise), caméra à la tête, IK du corps entier en VR ;
    conséquences reportées dans l'ADR-0003 (point ouvert Animation Blueprints renforcé), la ROADMAP (étape 2 : critères
    de l'évaluation de l'avatar ; étape 4 : question du **confort en VR** — téléportation ou déplacement continu,
    rotation par crans) et `CLAUDE.md`. La scène de test reste à la troisième personne.
- **Sous-étape 1.7 — partie A faite (2026-11-27)** :
  - fait : contenu local du test ignoré par git (`unreal/Content/Characters/`, `Fab/`, `RenderTest/`) ; recette
    `docs/render-test/assets.md` ; liste exacte `tools/dev/render-test-content.json` ;
  - fait : `tools/dev/setup-render-test.ps1` — copie **35 fichiers du mannequin (52,5 Mo)** depuis le moteur, sans
    `ABP_Unarmed` ni Control Rig ; `-VerifyReferences` demande à l'éditeur (script Python
    `unreal/Scripts/check_render_test_content.py`) les références manquantes. Il a trouvé un vrai manque (l'espace de
    mélange utilise 8 directions : 14 animations ajoutées) → **0 référence obligatoire manquante** ; 18 références
    « souples » sans effet (aperçus vers Quinn, Control Rig non chargé). Testé : copie, deuxième passage (rien à copier),
    fichier supprimé (recopié), moteur introuvable (erreur claire). `Eudoria.Editor.NoBlueprintLogic` passe avec ce contenu ;
  - **plugin Fab 0.0.23 installé sur E:** (`E:\Epic Games\UE_5.8\Engine\Plugins\Fab`, 117 Mo, actif par défaut).
    Le lanceur refusait l'installation (« existing install », ancien enregistrement vers C:) : avec l'accord du porteur,
    lanceur arrêté et enregistrement `…\Manifests\52E3D1DF6B8DABBF4846C85F5A078A29.item` renommé en `.item.bak`, puis
    réinstallation par le porteur. **Compilation C++ réussie aussitôt après** (le bug `FabToolset` de la 0.0.22 ne
    touche pas la 0.0.23 : plus de module `FabToolset`) ; l'éditeur charge le plugin sans erreur ; tests
    `Eudoria.Editor.*` OK ;
  - **cache du plugin Fab sur E:** : réglage `CacheDirectoryPath` (classe `FabSettings`, enregistré par projet et par
    utilisateur dans `Saved/`) → `E:\Dev\FabCache`, écrit par `setup-render-test.ps1` ; **relu par l'éditeur** (valeur
    d'origine : `C:/Users/…/Temp/FabLibrary`). M3 inutile. **Cache « Vault » du lanceur** réglé par le porteur sur
    `E:\Dev\EpicVaultCache` (M2). Preuve finale (rien écrit sur C:) au premier import ;
  - **tableau des assets proposé** (`docs/render-test/assets.md`) : 13 Megascans « forêt nordique » (sol, falaise en
    surplomb de 29 m, rochers, racines, tronc, souche, fougère, débris), tous gratuits, **licence standard de Fab**
    vérifiée sur chaque fiche ; licence lue sur fab.com/eula : le partage par **dépôt privé** est permis (la « zone
    grise » du plan n'en était pas une ; D1 reste justifiée par le quota) ; niveaux « Personnelle » et
    « Professionnelle » aux mêmes droits, tous deux à 0 € → « Professionnelle » recommandée. Tailles inconnues avant
    import (non affichées par Fab) ;
  - liste **validée par le porteur** (licence « Professionnelle ») ; **13 assets importés par le porteur**
    (M4, M5) : **4 300,9 Mo** dans `unreal/Content/Fab/` (budget 5 Go). `setup-render-test.ps1 -VerifyReferences` :
    **contenu complet, 0 référence obligatoire manquante, Nanite activé sur les 24 maillages** (le script vérifie
    désormais Nanite, lu dans le registre des assets sans les charger). `Eudoria.Editor.NoBlueprintLogic` passe sur
    tout le contenu. `render-test-content.json` complété (13 assets + matériaux partagés du plugin) ; tailles, qualité et
    dossiers notés dans `docs/render-test/assets.md` ;
  - **cache Fab resté sur E:** : `E:\Dev\FabCache` = 6 732 Mo ; `%LOCALAPPDATA%\Temp\FabLibrary` **absent** ;
  - **qualité homogène « High » (décision du porteur)** : 9 assets d'abord importés en « Raw » (8K) ; réimportés en
    « High » par le porteur ; le plugin gardait les 9 dossiers `Raw` en double (3 850,6 Mo) → supprimés **par l'éditeur**
    avec `unreal/Scripts/remove_fab_quality_tier.py`, après preuve qu'aucune référence extérieure ne les utilisait
    (détection elle-même prouvée sur un cas qui doit bloquer). **Contenu Fab : 1 331,0 Mo**, 63 textures 4K, **0 texture
    8K**. Défaut trouvé : la fougère en « High » avait **Nanite désactivé** (9 variantes) → activé par
    `unreal/Scripts/enable_fab_nanite.py` ; **Nanite sur les 25 maillages Fab**. `setup-render-test.ps1` vérifie
    désormais un seul niveau par asset, l'absence de 8K et Nanite (règles essayées sur un faux doublon). Corrigé au
    passage : chemins de script passés à l'éditeur avec des `/` (il lisait `\r` de `Scripts\remove…` comme un retour à
    la ligne) ; détail : `docs/render-test/assets.md` § 3 ;
  - C: a perdu ~1,8 Go pendant l'import sans cause trouvée dans nos outils : seuls ~230 Mo écrits aujourd'hui (traces
    du Bureau à distance de Windows dans `%LOCALAPPDATA%\Temp\DiagOutputDir`, 109 Mo ; registre d'assets du moteur
    `%LOCALAPPDATA%\UnrealEngine\5.8\Intermediate\CachedAssetRegistry_*.bin`, 118 Mo). Fichier d'échange (sur E:) : pic
    de 14,7 Go pendant la session ;
  - **⏸️ point de contrôle A présenté au porteur** (2026-11-27).
- **Plan de la sous-étape 1.7 ✅ validé par le porteur le 2026-11-27** (`docs/plans/etape-01-7.md`) : D1 à D8 =
  recommandations, avec deux compléments (§ 11.1) : point ouvert sur les Animation Blueprints / Control Rig ajouté à
  l'ADR-0003 et à la ROADMAP (décision à l'étape 2) ; seconde campagne de mesures identique après le passage à 32 Go
  (`docs/perf/README.md`).
- Plan de la 1.7 rédigé le 2026-11-27 (8 décisions au § 11). Constats : plugin Fab **pas réellement installé** (enregistré vers
  C:, dossier absent) ; **bug signalé** sur le forum d'Epic (Fab 0.0.22 + UE 5.8.4 du lanceur → compilation C++ cassée,
  `FabToolset`) → vérifié en premier, replis prévus ; Megascans redevenus gratuits sur Fab (05/11/2026, sources
  secondaires, licence à lire sur chaque fiche) ; RX 9060 XT **16 Go** ; le mannequin du moteur contient des Blueprints
  avec logique (`ABP_Unarmed`, Control Rig) → animation proposée en C++.
- **`start-db.ps1` corrigé (2026-11-27)** : lancé avec sa sortie redirigée (`*>`), il échouait sur le message normal de
  Docker « Container … Running » (PowerShell 5.1 change chaque ligne de stderr en erreur). La sortie de Docker est
  désormais convertie en texte, et seul le code de retour décide de l'échec. Vérifié à la main (pas de suite de tests
  pour les scripts) : défaut reproduit avec l'ancienne version ; nouvelle version, sortie redirigée ou non → démarrage
  (base arrêtée ou déjà lancée) et arrêt réussis ; Docker injoignable → toujours une erreur claire.
- **Sous-étape 1.6 ✅ validée par le porteur le 2026-11-27** (parties A et B).
- **Sous-étape 1.6 — partie B (C++) réalisée le 2026-11-26, ✅ validée par le porteur le 2026-11-27** (détail et écarts :
  `docs/plans/etape-01-6.md` § 19) : vérificateur de tickets C++ dans `EudoriaCore` (OpenSSL du moteur, code serveur
  seulement), **mêmes verdicts que le .NET sur les 50 jeux d'essai partagés** ; `FEudoriaSession::RequestEntryTicket` ;
  bout en bout Unreal ↔ noyau réussi (même UUID que `/me`) ; **38 tests Unreal** et **364 tests .NET** passent ;
  3 mutations C++ détectées. Deux défauts du vérificateur .NET de la partie A (exceptions non attrapées : base64url non
  canonique, UTF-8 invalide) trouvés, prouvés et corrigés.
- **Partie A ✅ validée par le porteur le 2026-11-26 ; ADR-0007 « Accepté »** (`CLAUDE.md` à jour). Partie A (détail et
  écarts : `docs/plans/etape-01-6.md` § 18) :
  - **ADR-0007** « Ticket d'entrée des mondes » rédigé (« Accepté » le 2026-11-26) ;
  - contrat core-v1 **1.4.0** : `POST /v1/worlds/{worldId}/entry-tickets` (200 / 400 `world_id_invalid` / 401 /
    404 `world_unknown` / 429) et `GET /v1/entry-tickets/keys` (JWK Set public, cache 5 min) ; format du ticket et règles
    de vérification décrits dans le contrat (tag `worlds`) ;
  - jeton d'accès retypé **`eudoria-access+jwt`**, seul type accepté par le noyau (les anciens jetons `JWT` reçoivent
    401 → le client renouvelle) ;
  - module Identité, dossier `EntryTickets/` : clé de signature **distincte** (le noyau refuse de démarrer si elle
    manque ou est identique à celle des jetons d'accès), `kid` RFC 7638, mondes connus `["sandbox"]` derrière
    `IKnownWorlds`, débits 30/min (tickets) et 60/min (clés) ;
  - **clé des tickets générée dans ton `.env`** (`IDENTITY_ENTRY_TICKET_SIGNING_KEY`, jamais affichée) ;
    `new-signing-key.ps1 -EntryTickets` ; `.env.example`, `run-core.ps1`, `docs/SETUP.md` à jour ;
  - **vérificateur tiers .NET** `core/tests/Eudoria.ThirdParty.WorldVerifier` (aucun lien avec le noyau, aucune
    librairie JWT) + ses tests ; **47 jeux d'essai partagés** `shared/test-vectors/entry-tickets/` (clés publiques
    seulement), que le C++ devra passer en partie B ;
  - **357 tests passent** (99 + 98 + 160), build 0 avertissement, format propre ; **5 tests de mutation détectés** ;
  - **lancement réel** vérifié (connexion → ticket → clés → refus ; journal sans `fail`/`warn`, sans ticket ni jeton) ;
    **tests Unreal relancés contre le noyau : 22 réussis** (le client accepte le nouveau type de jeton) ;
  - ROADMAP : critère « un composant tiers peut vérifier un jeton » **coché** (9 sur 11) ;
  - incident : Docker Desktop figé (moteur muet en mode économie de ressources) → arrêté et relancé, sans perte.
- **Plan de la sous-étape 1.6 ✅ validé par le porteur le 2026-11-26** (`docs/plans/etape-01-6.md`). Ticket d'entrée des mondes : JWT ES256 `typ: eudoria-entry+jwt`, 60 s (tolérance 15 s côté
  monde), audience `eudoria-world:<id>`, usage unique (`jti` retenus par le monde), signé par une **clé distincte** publiée
  en JWKS (`GET /v1/entry-tickets/keys`, `kid` RFC 7638) ; jeton d'accès retypé `eudoria-access+jwt` (seul type accepté
  par le noyau) ; premier monde `sandbox` (liste fermée dans `appsettings.json`) ; ADR-0007 à rédiger (« Proposé »).
  Décisions du § 13 : 1 = A (partie A noyau + vérificateur tiers .NET, **contrôle du porteur**, puis partie B C++),
  2 = clé distincte, 3 = oui, 4 = 60 s / 15 s, 5 = ADR-0007, 6 = `sandbox`.
- **Sous-étape 1.5 réalisée et ✅ validée par le porteur le 2026-11-25** (T5), après son test réel **T4 réussi** :
  création de compte, connexion, « Bienvenue », déconnexion, mauvais mot de passe refusé. Journaux de T4 relus : aucune
  erreur, aucun jeton ni mot de passe (seulement des noms de colonnes SQL). Remarque du porteur : contraste insuffisant
  des écrans (texte d'aide gris clair sur fond gris clair) → chantier transverse « Identité visuelle et ergonomie des
  interfaces » ajouté à la ROADMAP. ROADMAP : 4 critères de l'étape 1 cochés (8 sur 11 ; restent la vérification de
  jeton par un tiers (1.6), la scène de rendu (1.7), et « les tests passent » à revérifier en fin d'étape).
- **Plan de la sous-étape 1.5 ✅ validé par le porteur le 2026-11-25** (`docs/plans/etape-01-5.md`) : les 5
  recommandations du § 10 + complément sur le renouvellement (§ 10.1 : **un seul `/auth/refresh` à la fois**, les
  requêtes en 401 attendent son résultat puis sont rejouées ; test « deux 401 simultanés → un seul renouvellement »).
  T1 (5.8.4 visible dans la Bibliothèque du lanceur) et T2 (certificat approuvé) **faits par le porteur le 2026-11-25**.
- **1.5 — noyau en HTTPS fait (2026-11-25)** : `run-core.ps1` écoute sur `https://localhost:5443` seulement et refuse
  de démarrer si le certificat de .NET n'est pas approuvé ; `.env.example` et `.env` : `CORE_HTTPS_PORT=5443` ; contrat
  core-v1 **1.3.1** (adresse de développement) ; `docs/SETUP.md` (procédure du certificat, expiration 2027-11-24).
  Vérifié en réel : `curl` **sans `-k`** → 200 (certificat vérifié) ; HTTP refusé (5443 et 5080) ; inscription →
  connexion → `/me` → renouvellement → déconnexion → renouvellement refusé (401) ; journal sans `fail:`/`warn:`, sans
  mot de passe ni jeton. **229 tests passent**, build 0 avertissement, format propre. Non testé en réel : le message
  d'arrêt de `run-core.ps1` quand le certificat n'est pas approuvé (il aurait fallu retirer l'approbation).
- **1.5 — client Unreal, commits 3 à 5 faits (2026-11-25)**, chacun compilé (`tools/dev/build-unreal.ps1`, éditeur
  fermé) **sans erreur ni avertissement dans notre code** :
  - projet en fichiers texte (`unreal/Eudoria.uproject`, cibles, module `Eudoria`, plugin `EudoriaCore`,
    `Config/*.ini`, carte vide du moteur `/Engine/Maps/Entry`) → **aucun `.uasset`** ;
  - socle : réglages (`CoreBaseUrl=https://localhost:5443/v1`, refus de tout sauf `https://`), lecture pure des
    réponses du contrat, messages en français, transport HTTP remplaçable, session en mémoire avec **renouvellement
    unique** (§ 10.1 du plan) ;
  - front-end : écrans « Se connecter », « Créer un compte » (connexion automatique, message neutre), « Bienvenue »,
    construits en C++ (UMG) ; mode de jeu et contrôleur ;
  - **T3 fait par le porteur (2026-11-25)** : éditeur ouvert en ~3 min (shaders du moteur servis par le cache fourni),
    aucune question posée ; journal : `Found local data cache path=E:\Dev\UnrealCache\DDC` ✅, notre module chargé,
    aucune erreur venant de notre code (des « Condition failed » internes au moteur au démarrage, sans lien) ;
  - **tests Unreal : 20 sur 20 passent** (`tools/dev/test-unreal.ps1`, ~20 s, noyau lancé), dont
    « deux 401 simultanés → un seul renouvellement » et sa variante d'échec ; l'intégration prouve qu'Unreal accepte le
    certificat HTTPS approuvé. **3 tests de mutation détectés** (409 lu comme 400 ; `http://` accepté ; garde du
    renouvellement unique retirée → les deux tests du § 10.1 échouent) ;
  - défauts trouvés et corrigés : adresse du noyau coupée à `https:` (Unreal lit `//` comme un commentaire dans les
    `.ini` → valeur entre guillemets + test) ; conflit de noms entre fichiers de tests en compilation groupée (« unity ») ;
    focus clavier donné à un widget non focalisable (erreur au démarrage du client) ;
  - **client lancé de mon côté** (`run-client.ps1`) : démarre sans erreur, écran « Se connecter » affiché (capture de la
    fenêtre vérifiée). **Parcours à l'écran non fait par moi** : l'outil de contrôle de l'ordinateur ne reconnaît pas la
    fenêtre du client (programme de l'éditeur, absent du menu Démarrer) → ce sera T4 ;
  - **décisions du porteur appliquées (2026-11-25)** : (1) vérification « aucune logique Blueprint » en **C++ éditeur**
    (module `EudoriaEditor`, Python ne peut pas lire les nœuds) : 2 tests `Eudoria.Editor.*`, preuve avec un Blueprint
    temporaire fautif (détecté puis supprimé, rien sur disque), mutation de la règle détectée ; écart noté au § 14 du plan ;
    (2) plugin **AndroidFileServer désactivé** : après un nouveau lancement de l'éditeur, plus de `SecurityToken` dans
    `DefaultEngine.ini` ; réactivation notée dans la ROADMAP (fin d'étape 4, jeton hors du dépôt) ;
  - première compilation : 91 s, 12 actions. Le journal d'UBT n'affiche pas le nombre de tâches parallèles :
    confirmation de `MaxParallelActions` = 6 toujours en attente (à voir sur une compilation plus grosse) ;
  - **cache de l'UBA redirigé vers E:** (règle « tout sur E: ») : il allait dans
    `C:\ProgramData\Epic\UnrealBuildAccelerator` (jusqu'à 40 Go). `BuildConfiguration.xml` :
    `UnrealBuildAccelerator/RootDir = E:\Dev\UnrealCache\UBA` (réglage lu dans le code d'UBT 5.8, fichier validé contre
    le schéma, vérifié à la compilation suivante). Le dossier de C: reste, vide (0 Mo) : supprimable.
  Vérifications faites pour le plan :
  - `LauncherInstalled.dat` liste désormais UE 5.8.4 (`E:\Epic Games\UE_5.8`) → problème résolu ; reste le
    contrôle visuel dans la Bibliothèque du lanceur (action T1 du plan) ;
  - le plugin Fab 5.8 est enregistré vers `C:\Program Files\Epic Games\UE_5.8`, dossier inexistant → à régler en 1.7 ;
  - certificat HTTPS de .NET présent mais non approuvé ; Unreal 5.8 accepte sous Windows les certificats approuvés
    dans le magasin Windows (code du moteur lu) → option recommandée : `dotnet dev-certs https --trust`.
- **Tâches techniques de début d'étape faites (2026-11-24)** :
  - **DDC et Zen d'Unreal redirigés vers E:** par la variable d'environnement utilisateur
    `UE-LocalDataCachePath = E:\Dev\UnrealCache\DDC`. Le code d'UE 5.8 (`ZenServerInterface.cpp`) fait suivre
    Zen automatiquement : ses données iront dans `E:\Dev\UnrealCache\DDC\Zen`. Pris en compte par les
    programmes lancés **après** ce changement (lanceur Epic à redémarrer s'il était ouvert).
    À confirmer au premier lancement de l'éditeur (1.5) : ligne `Found local data cache path=` dans le journal.
  - Anciens caches supprimés (tableau ci-dessous) : **1,95 Go libérés sur C:** (70,8 Go libres).
  - `%APPDATA%\Unreal Engine\UnrealBuildTool\BuildConfiguration.xml` : `MaxParallelActions` = 6,
    `ParallelExecutor/MemoryPerActionBytes` = 2 Gio ; fichier validé contre le schéma XSD d'UBT.
    **Vérifié dans le code d'UBT 5.8** (`ExecutorFactory.cs`, `UBAExecutor.cs`) : l'UBA, toujours utilisé
    en 5.8, reçoit `MaxParallelActions` et lit `MemoryPerActionBytes` → **inutile de désactiver l'UBA**.
    Confirmation pratique (nombre de tâches parallèles dans le journal d'UBT) à la première compilation (1.5).
  - Verrou git périmé `.git/stale-maintenance-lock-from-claude-chat` supprimé.
- **Plan de la sous-étape 1.4 validé** le 2026-11-24 (8 recommandations + compléments du porteur : IPv6 compté par
  préfixe /64 ; liste de mots de passe SecLists **1 million + liste française**, choix du porteur).
- **Sous-étape 1.4 réalisée et ✅ validée par le porteur le 2026-11-24** (`docs/plans/etape-01-4.md`, § 15) :
  - contrat core-v1 **1.3.0** : `POST /v1/me/password`, `POST /v1/me/sessions/revoke-all`, réponses 429 (`Retry-After`)
    et 503 `server_busy`, codes `password_too_common`, `password_unchanged`, `too_many_attempts` ;
  - **limitation des tentatives** : échecs comptés par e-mail + adresse (5 gratuits, puis 1 → 15 min) et par e-mail seul
    (20 en 15 min), e-mail connu ou non, mot de passe **non vérifié** pendant un blocage ; débit par adresse (IPv4, ou
    **IPv6 /64**) sur connexion, inscription, renouvellement et routes du compte ; au plus 4 hachages simultanés ;
  - **mots de passe courants** refusés (29 961 entrées, 417 Kio, script `tools/dev/build-password-blocklist.ps1`) + mots du
    contexte (pseudo, début de l'e-mail, « eudoria ») ;
  - **changement de mot de passe** et **« tout déconnecter »** : toutes les sessions révoquées et **jetons d'accès coupés
    aussitôt** (colonne `tokens_valid_after`, migration `AddTokensValidAfter`) ; course avec un renouvellement corrigée ;
  - **inscription égalisée** : mêmes requêtes SQL pour « e-mail utilisé » et « inscription réussie » (`INSERT … ON CONFLICT`),
    **plus d'erreur EF Core** dans les journaux ;
  - **229 tests passent**, 7 tests de mutation détectés, build 0 avertissement, format propre ; lancement réel vérifié
    (journal sans `fail:`) ; **mesures de durée non concluantes** (poste chargé pendant la mesure, à refaire).
- **Plan de la sous-étape 1.3 validé** le 2026-11-24 (7 recommandations + compléments du porteur : audience `eudoria-core`,
  `MapInboundClaims = false`, `RequireSignedTokens` / `RequireExpirationTime` explicites, version stricte de la rotation).
- **Sous-étape 1.3 réalisée et ✅ validée par le porteur le 2026-11-24** (`docs/plans/etape-01-3.md`, § 14) :
  - contrat core-v1 **1.2.0** : `POST /v1/auth/login`, `/v1/auth/refresh`, `/v1/auth/logout`, `GET /v1/me` ;
  - jeton d'accès **JWT ES256** 15 min (audience `eudoria-core`) ; jeton de renouvellement aléatoire, **empreinte SHA-256**
    en base (`identity.refresh_tokens`, migration `CreateRefreshTokens`), rotation à chaque usage, 7 jours / session 30 jours,
    réutilisation = session révoquée ; déconnexion = session révoquée ;
  - **ré-hachage à la connexion** des empreintes Argon2id à l'ancien coût (prouvé en réel) ;
  - clé de signature dans `.env`, générée par `tools/dev/new-signing-key.ps1` (fait sur ton poste, jamais affichée) ;
  - **168 tests passent**, 6 tests de mutation détectés, build 0 avertissement, format propre ; lancement réel vérifié ;
  - un défaut de cache de la librairie de Microsoft trouvé et corrigé (§ 14 du plan).
- **Plan de la sous-étape 1.2 validé** le 2026-11-24 (choix du porteur : § 9.1 du plan ; NSec vérifié : MIT, maintenu).
- **Sous-étape 1.2 réalisée et ✅ validée par le porteur le 2026-11-24** :
  - contrat `POST /v1/accounts` (core-v1 1.1.0) ; module `Eudoria.Core.Identity` (règles, NFKC, Argon2id via NSec,
    modèle, migration `CreateAccounts`, route) ; `tools/dev/migrate.ps1` ;
  - **102 tests passent** (unitaires, intégration, concurrence, journaux, contrat), build 0 avertissement, format propre ;
    tests de mutation : NFKC retiré et course au pseudo cassée → détectés ;
  - **vérifié en lancement réel** (migration, noyau, inscriptions par `curl`, table inspectée) — détail : § 12 du plan ;
  - **Smart App Control désactivé par le porteur** le 2026-11-24 (il bloquait les DLL recompilées) ;
  - **Argon2id porté à 64 Mio / 3 passes / p = 1** (RFC 9106, décision du porteur) : médiane **75–87 ms** par hachage sur le
    poste, dans la cible 50–200 ms ; les comptes existants seront ré-hachés à la connexion (1.3) ; 102 tests passent.
- **Plan de la sous-étape 1.1** (`docs/plans/etape-01-1.md`) validé par le porteur (SDK 11 épinglé, cache NuGet sur E:, dépendances).
- **ROADMAP** : sous-étape **1.7 — Test de rendu** ajoutée (scène après connexion, troisième personne en C++,
  Lumen + Nanite, assets Fab gratuits, mesures images/s / mémoire vidéo / RAM notées dans `docs/`, validation de l'ADR-0003).
- **Sous-étape 1.1 réalisée et ✅ validée par le porteur le 2026-11-24** :
  - cache NuGet redirigé : variable utilisateur `NUGET_PACKAGES = E:\Dev\NuGet\packages` ;
  - `.gitignore` : règles .NET ajoutées, règles `*.sln`/`*.slnx` limitées à `unreal/` ;
  - contrat `shared/api/core-v1.yaml` (OpenAPI 3.1) : `GET /v1/health/live`, `GET /v1/health/ready` ;
  - PostgreSQL **18.7** via `tools/dev/docker-compose.yml` (127.0.0.1 seulement, volume Docker sur E:),
    scripts `start-db.ps1` / `run-core.ps1`, `.env.example` ; ton `.env` local a été créé avec un mot de passe
    aléatoire (jamais affiché, jamais commité) ;
  - noyau `core/` (net10.0, SDK 11 épinglé par `global.json` à la racine) : refuse de démarrer sans chaîne de connexion ;
  - **vérifié en lancement réel** : live → 200, ready → 200 (base démarrée) / 503 `{"status":"unavailable"}`
    en 42 ms (base arrêtée), route inconnue → 404, mot de passe absent des journaux ;
  - **10 tests passent** (intégration + contrat, base PostgreSQL jetable via Testcontainers) ; un test de mutation
    (réponse volontairement faussée) fait bien échouer 2 tests ; build 0 avertissement ; `dotnet format` propre ;
  - écarts par rapport au plan : § 10 de `docs/plans/etape-01-1.md`.
- Au premier lancement de `dotnet`, le SDK a créé un certificat HTTPS de développement **non approuvé** (normal,
  sans effet) ; l'approuver (`dotnet dev-certs https --trust`) reste à décider en 1.5.

## 🧹 Traces de l'ancienne installation d'Unreal (décisions du porteur, 2026-11-24)

| Trace | Emplacement | Taille | Décision |
|---|---|---|---|
| Bibliothèque Fab | `%LOCALAPPDATA%\Temp\FabLibrary` | 6,12 Go | ✅ **Supprimée** le 2026-11-24 |
| Ancien cache de données dérivées (DDC) | `%LOCALAPPDATA%\UnrealEngine\Common\DerivedDataCache` | 1,46 Go | ✅ **Supprimé** le 2026-11-24 (après redirection vers E:) |
| Ancien cache Zen | `%LOCALAPPDATA%\UnrealEngine\Common\Zen` | 0,43 Go | ✅ **Données supprimées** le 2026-11-24 (`Zen\Data`, 0,37 Go). `Zen\Install` (programme Zen, 0,06 Go) conservé : l'éditeur s'en sert |
| Cache de l'ancien projet « Eudoria » | `%LOCALAPPDATA%\UnrealEngine\Eudoria` | 0,12 Go | ✅ **Supprimé** le 2026-11-24 (projet non conservé) |
| Clé de registre « 4.0 » | `HKLM\SOFTWARE\EpicGames\Unreal Engine\4.0` | — | 🚫 **Ne pas toucher** |
| Réglages d'anciennes versions | `%LOCALAPPDATA%\UnrealEngine\4.27`, `\5.3`, `\5.5`, `\6.0` | ~0 Go | 🚫 **Ne pas toucher** |
| Réglages éditeur 5.8 | `%LOCALAPPDATA%\UnrealEngine\5.8` | 0,12 Go | À garder (installation actuelle) |

## ⚠️ Problèmes connus / points d'attention
- **Mesures de durée de la 1.4 refaites le 2026-11-30 (session autonome n° 3)** — détail : `docs/plans/etape-01-4.md`,
  § 15 « Mesures refaites au repos ». Écarts des médianes (≈ 100 ms par requête) : inscription −4,9 / +2,7 / 0,0 ms,
  connexion −0,3 / +2,3 / −0,9 ms → **aucune direction constante**. **Critère jugé tenu par le porteur le 2026-12-04**
  (égalité prouvée par le test des requêtes SQL identiques ; écarts = bruit) : **sujet clos**. Historique ci-dessous.
- *(historique)* **Tâche non bloquante (décision du porteur, 2026-11-24) : refaire plus tard, PC au repos, les mesures de durée de la 1.4**
  (aucun jeu ni gros programme ouvert ; ne bloque pas la 1.5). Mesures : inscription « nouvel e-mail » / « e-mail utilisé »,
  connexion « e-mail inconnu » / « mauvais mot de passe ») : pendant la mesure, un jeu tournait (0,6 Go de RAM libre),
  bruit de ±15 ms. L'égalité des requêtes est prouvée par un test ; seule la mesure chiffrée manque.
- **Dette (1.4)** : compteurs d'échecs **en mémoire** (remis à zéro au redémarrage du noyau, non partagés entre plusieurs
  instances) → stockage partagé à prévoir avec l'hébergement (étape 6). Un attaquant qui connaît un e-mail peut le
  bloquer 15 min (20 échecs) : à revoir avec la double authentification.
- **Dette (1.4)** : derrière un proxy (hébergement), configurer les en-têtes transmis (`ForwardedHeaders`, proxys de
  confiance), sinon tous les clients auraient la même adresse. Vérification en ligne « Have I Been Pwned » : avant
  toute ouverture publique.
- Listes de mots de passe téléchargées : `E:\Dev\_downloads\seclists` (8,9 Mo, jamais commitées, supprimables ; il
  faut les retélécharger pour reconstruire la liste).
- **Dette (décision du porteur, 2026-11-24, plan 1.3)** : renouvellement strict — si la réponse d'un renouvellement est
  perdue (réseau instable) et que le client réessaie, la session est coupée. Prévoir un éventuel **délai de grâce**
  quand les clients mobile et VR arriveront.
- Comptes créés en 1.2 avec l'ancien coût Argon2id (19 Mio / 2 passes) : **ré-hachés automatiquement à leur prochaine
  connexion** (mécanisme livré en 1.3) ; 6 comptes locaux concernés.
- **Dette (1.3)** : les jetons de renouvellement expirés ne sont jamais supprimés de la table (nettoyage à prévoir) ;
  une déconnexion simultanée à un renouvellement de la même session peut laisser vivre le nouveau jeton (cas théorique ;
  le même cas avec « tout déconnecter » est corrigé en 1.4).
- `new-signing-key.ps1` laisse ~9 Mo de compilation dans `%TEMP%\dotnet\runfile` (C:, supprimable).
- **Sauvegarde** : le dépôt est sur GitHub ; la seconde sauvegarde indépendante recommandée par l'ADR-0006 (disque externe) n'est pas encore en place.
- Quota LFS gratuit de GitHub : 10 Gio de stockage et 10 Gio de téléchargement par mois — à surveiller dès l'arrivée des premiers assets.
- **.NET** : Visual Studio 18.12 a installé le SDK **11** (et non 10). Le runtime .NET 10 LTS est présent et le SDK 11 compile pour net10.0 : conforme à l'ADR-0001. Décision (2026-11-24) : SDK 11 épinglé par `global.json`, cible `net10.0`.
- **Tests du noyau** : Docker Desktop doit être démarré (base jetable Testcontainers).
- **Mémoire vive : 16 Go** (32 recommandés). Passage à 32 Go prévu avant l'étape 3. En attendant : `MaxParallelActions` = 6 (fait ; s'applique à l'UBA d'après le code d'UBT 5.8). Retirer la limite une fois à 32 Go.
- **Disque C:** ~71 Go libres ; il descend temporairement pendant les installations.
- ~~`LauncherInstalled.dat` ne liste pas encore UE 5.8~~ : résolu (vérifié le 2026-11-24) ; contrôle visuel dans la
  Bibliothèque du lanceur à faire par le porteur (T1 du plan 1.5).
- **Compilateur MSVC 14.52** « plus récent que la version préférée » d'UE 5.8 (14.50) : UBT l'accepte avec un
  avertissement, et signale un avertissement C4864 dans un en-tête **du moteur** (`Misc/Attribute.h`), pas dans notre
  code. Rien à faire tant que ça compile ; installer MSVC 14.50 serait une installation (accord du porteur requis).
- ~~Plugin Fab enregistré vers un dossier inexistant de C:~~ : résolu le 2026-11-27 (0.0.23 sur E:). L'ancien
  enregistrement renommé `…\Manifests\52E3D1DF6B8DABBF4846C85F5A078A29.item.bak` est supprimable à la fin de la 1.7.
- La limite mémoire WSL (4 Go) s'applique aussi à la distribution Ubuntu déjà présente sur le PC.
- **Trace sur C: (2026-11-27)** : le moteur garde un registre d'assets en cache dans
  `%LOCALAPPDATA%\UnrealEngine\5.8\Intermediate\CachedAssetRegistry_*.bin` (118 Mo). Petit ; à surveiller s'il grossit.
- **Cache du plugin Fab** (`E:\Dev\FabCache`, 8,4 Go) : simple copie des téléchargements, vidable une fois la 1.7 finie
  (`Fab.ClearCache` dans l'éditeur, décision du porteur).
- Unreal 5.9 est en Preview (2026-11-09) ; on reste sur 5.8.x.

## ⏭️ Prochaine étape exacte
- **Étape 2 démarrée le 2026-11-28** : branche `etape-02-avatars` créée depuis `main`.
- **Plan de la sous-étape 2.1 (évaluation de l'avatar) proposé** : `docs/plans/etape-02-1.md` — questions Q1 à Q10
  (la plus risquée : personnalisation d'un MetaHuman **par le joueur, dans le jeu** ; Mutable « prêt pour la
  production » en 5.8, mais rien d'officiel sur la forme du visage à l'exécution), méthode R → P → M avec points de
  contrôle, critères E1–E6, alternatives A–E, actions manuelles M1–M8, risques 16 Go.

- **Plan 2.1 ✅ validé par le porteur le 2026-11-28** : D1, D2, D3, D6 = recommandations ; D5 = compromis E (bibliothèque
  de visages + reste réglable), avec vérification prioritaire du **mélange de visages dans le jeu** et estimation des
  combinaisons ; D4 = test réel au **Meta Quest** (Link / Air Link) au point P, liste des installations d'abord ;
  **nom affiché = pseudo, décision définitive** (idée de nom d'affichage retirée de la ROADMAP).
- **Phase R faite (2026-11-28)** : `docs/research/2026-11-avatars.md`. Principaux constats :
  - tout est déjà dans le moteur (MetaHuman, Mutable, RigLogic, DNACalib, IK, OpenXR) : **rien à installer** ;
  - **mélange de visages officiel impossible dans le jeu** (doc Epic + code réservé à l'éditeur + licence « Engine
    Tools ») ; **voie non officielle** proposée (morphoses Mutable + DNA recalculé par DNACalib) → essai P1 en premier ;
  - ~20 visages sans mélange contre ~1 730 avec mélange de 2 (pas de 10 %) pour 20 visages préparés ;
  - MetaHuman impose des Animation Blueprints d'Epic (post-traitement) → règle R1 probable ;
  - licence : créateur dans le jeu OK ; interdits : modules d'éditeur dans le client, entraînement d'IA ;
  - **Meta Horizon Link déjà installé** (1,7 Go sur C:, moteur OpenXR actif) : rien à installer pour le casque.

- **Point de contrôle R ✅ (2026-11-28)** : feu vert de la phase P (P1 → P6) ; **P1 limité à ~1 session** (échec →
  compromis E pur, puis P2) ; casque **Meta Quest 3 par câble** ; trois points de licence ajoutés à la ROADMAP
  (étapes 9 et 10, chantier « Intelligence artificielle ») et à reprendre dans l'ADR-0009 (plan § 8.1.1).
- Fiche Fab de T1 vérifiée : **Mutable Sample** (Epic, gratuit, licence standard de Fab, « Complete project »,
  UE 5.5–5.8, dernière mise à jour **20/08/2026** alors que l'article d'Epic sur la version 5.8 avec MetaHuman date du
  27/10/2026 → **à vérifier à l'ouverture** que le MetaHuman « Ada » est bien inclus). Taille non affichée sur la fiche.
  Dossier `E:\Dev\Proto` créé (vide). C: : 65 Go libres avant téléchargement.

- **Phase P démarrée (2026-11-28)** — détail : `docs/plans/etape-02-1.md` § 13 :
  - prototype `E:\Dev\Proto\AvatarEval` (Mutable Sample, créé par le porteur) : **7,6 Go** ; copie du lanceur dans
    `E:\Dev\EpicVaultCache` : 7,6 Go (supprimable plus tard) ; **C: : −12 Mo seulement** ;
  - l'exemple contient **un seul visage MetaHuman** (4 LOD, 0 morphose, ~41 Mo), 5 catégories de vêtements,
    2 coiffures MetaHuman → **T2 inutile** ;
  - **P1a fait** (inspection du visage) ; **P1 bloqué** : il faut un 2e visage, donc **C1 « MetaHuman Creator Core
    Data »** (option du moteur, absente, taille dans le lanceur) et **T3a « Dean »** (Fab, gratuit, 428,79 Mo).

- **P1 prolongé d'une session (consigne du porteur, 2026-11-29)** — détail : plan § 13.8 :
  - Kelvin et Lorenzo assemblés ; morphose d'identité A → B sur 3 paires (Ada → Vivian, Kelvin → Lorenzo, Ada → Kelvin)
    à 0 / 40 / 60 / 100 %, rig de A conservé ; neutre, sourire, clignement, bouche ; face et profil ; **128 captures**,
    6 planches dans `E:\Dev\Proto\AvatarEval\Saved\P1Screen\planches` ;
  - à mon avis : forme progressive et propre, **expressions correctes**, **cheveux, sourcils, cils sans flottement** ;
    défauts : **col du t-shirt déchiré** quand le cou change beaucoup, peau restant celle de A ; non testé : cheveux
    longs, expressions en mouvement, LOD 1–7, VR.

- **Décision du porteur (2026-11-29)** : **mélange de visages dans le jeu, sur la bibliothèque de visages** ; compromis
  E = repli. Brouillon **ADR-0009** créé (`docs/decisions/0009-avatars.md`, « Proposé ») avec 6 conditions à vérifier
  avant acceptation : cou, cheveux longs, expressions en mouvement, LOD 1–7, performances, technique non officielle.

- **P2 fait (2026-11-29)** — détail : plan § 13.9 : personnage C++ à la première personne dans le prototype ; tête
  invisible pour soi, **ombre conservée (cheveux longs compris)**, tête visible de l'extérieur ; **trou au cou** trouvé
  puis corrigé (copie « cou seul » visible par soi) ; limites : copie du cou non animée, corps en pose A, pas encore en
  version empaquetée, cheveux longs sur visage mélangé non testés. Planche : `E:\Dev\Proto\AvatarEval\Saved\P2Screen\P2_premiere_personne.jpg`.

- **Session autonome du 2026-11-30 (porteur absent)** — détail : plan § 13.10 : P3 (personnalisation Mutable +
  mélange de visages dans le jeu + bascule Tab vers la première personne + chronomètre) et P4 (sauvegarde texte
  rechargée à l'identique), P6 (`UAnimInstance` C++ + post-traitement RigLogic d'Epic) et P5 (IK, cibles simulées)
  **faits et testés dans une version empaquetée**. **Phase M faite** (en l'absence du porteur, chiffres sans
  conclusion) : `docs/perf/2026-11-30-2.1-avatars-16go.md` — images/s au pire en Haute : 0 avatar 132, 1 → 108,
  5 → 59, 10 → 46, 20 → 40, 10 en LOD bas → 50.
- **Problèmes connus** : 1re génération Mutable en échec au tout premier lancement depuis l'éditeur (relance auto 1 s
  après, sans souci en version empaquetée) ; trou dans le sweat (en fait le cou morphosé qui traverse le haut, point 3) ; peau toujours celle d'Ada ;
  cheveux longs sur visage mélangé, expressions en mouvement : non testés ; S5 relancé une fois (profil CSV verrouillé) ;
  conditions de la phase M légèrement différentes de la 1.7 (voir le fichier de résultats).

#### 🎮 Point de contrôle P — comment retester la version empaquetée (version n° 5 : corrections 1 à 4, cheveux simulés, mode VR)
Lancer (fenêtre 1600 × 900 ; enlever `-windowed …` pour le plein écran) :
```powershell
& "E:\Dev\Proto\AvatarEvalBuild\Windows\MutableSample.exe" -windowed -resx=1600 -resy=900
```

| Touche | Effet |
|---|---|
| **Tab** | bascule **personnalisation ↔ première personne** |
| Haut / Bas | choisir une ligne du menu (personnalisation) |
| Gauche / Droite | changer la valeur : « Visage % Ada (base) / Vivian / Kelvin / Lorenzo » (**total toujours 100 %** : monter une ligne baisse les autres), coiffure, haut, chaussures, bas |
| **F** | gros plan sur le visage (personnalisation) |
| R | configuration aléatoire · **Origine** (Home) : valeurs par défaut |
| F5 / F9 | sauvegarder / recharger la configuration (texte JSON : `…\Windows\AvatarEval\Saved\P3\avatar.json`) |
| ZQSD (ou WASD) + souris | marcher et regarder (première personne) ; **Maj** enfoncée : courir |
| I | IK des mains vers des cibles simulées (P5, désactivé par défaut) |
| Échap puis Alt+F4 | quitter |

Le temps de chaque génération s'affiche sous le menu et s'écrit dans `…\Saved\P3\generation_times.csv`.
**À regarder** : (1) le mélange à 100 % (pousser une ligne au maximum) ; (2) la coupe afro ; (3) le cou et le sweat
avec Kelvin ou Lorenzo à 100 % ; (4) la marche et la course à la première personne (regarder ses pieds) et la pose
des mains au repos (Tab pour voir de l'extérieur). **Changement à connaître** : la physique des cheveux est **rétablie** (cause de l'afro trouvée :
solveur « Cosserat Rods », remplacé par « Angular Springs »).

#### 🥽 Test au casque (Meta Quest 3 par câble) — à revérifier (version empaquetée n° 6, rien à installer)
**Avant** : Meta Horizon Link est déjà installé et c'est le **runtime OpenXR actif** du PC (vérifié dans le registre).
1. Brancher le Quest 3 au PC avec le **câble USB-C** (Link) ; lancer **Meta Horizon Link** sur le PC.
2. Dans le casque : Paramètres rapides → **Quest Link** → Lancer. Attendre l'environnement Link.
3. Sur le PC (PowerShell) :
```powershell
& "E:\Dev\Proto\AvatarEvalBuild\Windows\MutableSample.exe" -vr
```
4. Se tenir debout au milieu de l'espace de jeu, regarder devant soi, appuyer sur **B** (recentrer).

| Commande (manettes Touch) | Effet |
|---|---|
| Stick gauche | marcher dans la direction du regard (Maj au clavier : courir) |
| **Stick droit gauche / droite** | **rotation par crans de 45°** (aussi flèches ← → du clavier) |
| **B** (ou touche C) | **recentrer la vue** |
| Y (ou Tab) | personnalisation ↔ première personne |
| X (ou I) | IK des cibles simulées (test P5, désactivé par défaut) |
| Échap puis Alt+F4 (PC) | quitter |

**À revérifier en premier (correction du 2026-12-03)** : debout, après **B**, baisser la tête lentement : tout droit,
à mi-chemin, vers les pieds, puis menton contre la poitrine. On doit voir le sweat, les bras et les pieds, **jamais
l'intérieur** du cou ou du torse. Recommencer en tournant la tête à gauche et à droite, en se penchant, en marchant au
stick, puis accroupi. Si l'intérieur réapparaît : noter la position de la tête (angle, penché ou non).
Comparaison avant / après en images : `E:\Dev\Proto\AvatarEval\Saved\P3\vr_avant_apres.jpg` (ligne 1 : avant ; lignes 2
et 3 : après, casque simulé ; ligne 4 : écran du PC).

**À juger aussi** : en baissant les yeux, son corps (tête invisible, cou, mains), les **mains qui suivent les manettes**
(position seulement, pas encore la rotation des poignets), la tête et le cou qui suivent le casque, l'ombre, le
confort (rotation par crans, marche au stick). **Limites connues** : les yeux de l'avatar sont placés à la hauteur du
casque, donc les pieds peuvent flotter ou s'enfoncer si ta taille diffère de celle de l'avatar ; pas de jambes animées
par le casque (seulement repos / marche). Sans casque branché, `-vr` affiche « aucun casque connecté » dans le journal
et le jeu continue à l'écran (vérifié).

- **Point de contrôle P (2026-11-30, porteur)** — détail : plan § 13.11. À corriger : (1) mélange de visages qui
  dépasse 100 % ; (2) coupe afro cassée + part des cheveux strands dans le coût ; (3) cou qui réapparaît quand le
  visage change (condition C1 de l'ADR-0009) ; (4) jambes immobiles à la première personne (reprendre la marche et la
  course de la 1.7) et mains peu naturelles sans IK. Pour plus tard : (5) commandes et interface → ROADMAP, chantier
  « Identité visuelle et ergonomie ».

**Fait le 2026-12-04 (soir)** — détail : plan 2.3 § 9.10 :
- copie intacte de l'exemple **vérifiée** (356 paquets présents, aucun fichier modifié après la création), empreintes
  écrites, contenu d'Epic copié dans le projet (2ᵉ passage : rien ne change ; `-Check` OK) ;
- **règle R1** (ADR-0010) : liste blanche des 3 assets d'Epic avec empreintes, règles des Animation Blueprints et des
  Control Rig, tests du test ; **49 tests Unreal, 0 échec** ;
- **retouches par script** (sans les visages) : solveur de l'afro, squelette du corps compatible avec le mannequin ;
  retouche rendue **stable à l'octet près** (maillage d'aperçu fixé), vérifiée par `setup-avatars.ps1 -Check` ;
- **`CO_Eudoria`** dans le dépôt (premier asset en Git LFS, 75 Ko), morphoses temps réel activées, compilé, 12 paramètres.
- Problème connu : RAM libre descendue à **0,17 Go** pendant des lancements de l'éditeur, avec un client de jeu
  (League of Legends, ~3 Go) ouvert pendant la session ; aucune opération n'a échoué.

**Prochaine étape exacte** — point de contrôle 2 de la 2.3 (plan § 9.11) :
1. ✅ **Porteur (2026-12-05)** : **D6 = méthode (b)** — couleurs de peau et de cheveux appliquées **en C++ par le jeu**
   sur les matériaux générés, essai court avec l'acteur avatar (**2.4**) ; `CO_Eudoria` jamais modifié à la main.
   Connexion Epic : faite par le porteur lui-même ; vérification par un visage de test (plan 2.3 § 9.12).
2. ✅ **Claude, session autonome n° 5 (2026-12-05)** : **29 visages** fabriqués, morphoses sans le cou (couture immobile,
   mesurée), test des solveurs (étape 7), captures et mesures des corps masculins candidats (plan 2.3 § 9.13).

**Prochaine étape exacte** — point de contrôle 3 de la 2.3 (plan § 9.14) :
1. **Porteur** : regarder les planches (`unreal/Saved/AvatarBoards/`) et répondre aux 4 questions du § 9.14 (emplacement
   des morphoses, dossier atelier, **corps masculin**, rampe du cou).
2. **Claude**, ensuite : selon les réponses — placer la tête aux morphoses (et la brancher dans `CO_Eudoria`),
   refabriquer le corps masculin choisi sans vêtements et le réajuster au cou ; puis, au point de contrôle suivant,
   le réajustement des vêtements ; enfin le catalogue généré depuis `CO_Eudoria` (étape 5) et le bilan (étape 8).

### Avant l'étape 2 (historique)
- **Étape 1 terminée** (🟢 le 2026-11-28) : `etape-01-identite` fusionnée dans `main` (merge sans avance rapide), tag
  `etape-1`, branche conservée.
- **ROADMAP :** 11 critères de l'étape 1 sur 11 cochés.

1. **Porteur** : décider quand démarrer l'**étape 2 — Création et personnalisation des avatars**. Elle commence par
   l'évaluation de MetaHuman (courte étude avec prototype, conclue par un ADR) et par la décision sur la règle des
   Animation Blueprints / Control Rig (ADR-0003, ADR-0008).
2. **Claude, au démarrage de l'étape 2** : créer la branche `etape-02-avatars` depuis `main`, puis proposer le
   découpage de l'étape et le plan de la première sous-étape (évaluation de MetaHuman), avant tout code.
3. *Vers Noël 2026* : passage à 32 Go (RAM commandée), puis : retirer `MaxParallelActions` / `MemoryPerActionBytes`, relever
   la mémoire de WSL, campagne 2 de mesures (Lumen logiciel et matériel, `docs/perf/README.md`), refaire les mesures des avatars.
