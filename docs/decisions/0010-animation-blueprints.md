# ADR-0010 — Animation Blueprints et Control Rig : règle R1 (précision de l'ADR-0003)

- **Statut :** Proposé (rédigé le 2026-11-30 pendant une session autonome ; **décision du porteur à venir**)
- **Date :** 2026-11-30
- **Précise :** ADR-0003, règle de travail n° 2 (« pas de logique dans les graphes Blueprint ») et son point ouvert
  « Animation des avatars ».
- **Liée à :** ADR-0008 (première personne, IK en VR), ADR-0009 (avatars) ; plan `docs/plans/etape-02-1.md` § 8.2,
  § 13.10–13.12.

## Contexte

L'ADR-0003 interdit toute logique dans les graphes Blueprint : un Blueprint n'est qu'un enfant d'une classe C++ qui
assigne des assets et des réglages. Le test automatique `Eudoria.Editor.NoBlueprintLogic`
(`unreal/Source/EudoriaEditor/Private/Tests/EudoriaBlueprintRulesTests.cpp`) le vérifie.

Les avatars posent un cas particulier : Unreal anime normalement un personnage avec des **Animation Blueprints**
(graphe de poses) et des **Control Rig**, et les MetaHumans arrivent avec des assets d'Epic de ce type, nécessaires à
leur fonctionnement.

Ce que le prototype de la 2.1 a montré (projet jetable `AvatarEval`, hors dépôt) :
- **Tout le corps peut être animé en C++ sans aucun graphe** : classe C++ dérivée d'`UAnimInstance` avec son
  « proxy » (calcul de pose sur le fil d'animation) : repos / marche / course dans 4 directions par vitesse, os
  racine bloqué, tête qui suit le regard, IK à deux os des bras (P5, P6, point 4).
- **Le visage peut aussi être piloté en C++** (recopie de la pose du corps, lecture d'une animation d'expression dont
  les courbes sont transmises) **mais il a besoin de l'Animation Blueprint de post-traitement d'Epic**
  `ABP_Face_PostProcess` (RigLogic), qui calcule les os du visage à partir des courbes. Il a tourné sans modification
  dans toutes les versions empaquetées.
- Le code C++ « sans graphe » devient lourd pour des besoins plus riches (machines à états, transitions fines, IK des
  pieds au sol, couches) : chaque nœud que le graphe d'Unreal offre doit être réécrit et maintenu.

## Options

- **R1 — « Graphe d'assemblage seulement » (recommandée)** : voir la décision proposée ci-dessous.
- **R2 — Tout en C++, aucun graphe** : prouvé possible pour le corps (prototype), mais l'Animation Blueprint de
  post-traitement d'Epic reste indispensable pour le visage MetaHuman ; R2 obligerait à réécrire RigLogic côté
  visage ou à l'accepter quand même en exception (ce qui revient à R1). Coût de développement élevé pour un porteur
  seul.
- **R3 — Graphes libres pour l'animation** : simple, mais la logique n'est plus relisible en texte ni testable, et
  contredit l'esprit de l'ADR-0003.

## Décision proposée : R1

1. **Toute la logique d'animation est en C++** : une classe dérivée d'`UAnimInstance` (et de son proxy) calcule les
   variables (vitesse, direction, cibles d'IK, poids, regard…). Aucune logique dans un graphe d'événements.
2. **Nos propres Animation Blueprints** ne sont autorisés que **comme enfants de ces classes C++** et leur graphe
   d'animation ne fait qu'**assembler des poses** avec des nœuds d'une **liste fermée** : lecture d'animation et de
   blend space, mélanges (par booléen, entier, poids, couches par os), « Copy Pose From Mesh », machines à états
   **dont les transitions ne lisent qu'une variable C++** (booléen ou comparaison simple), nœuds d'IK et de Control
   Rig **dont les cibles viennent du C++**, sortie de pose. Le graphe d'événements reste vide.
3. **Assets d'Epic sur liste blanche** : les Animation Blueprints et Control Rig fournis par Epic et nécessaires aux
   MetaHumans (ex. `ABP_Face_PostProcess`, `ABP_Clothing_PostProcess`, `Face_ControlBoard_CtrlRig`,
   `CR_MetaHuman_HeadMovement_IK_Proc`) sont acceptés **tels quels, non modifiés**, listés nommément. Toute
   modification les fait sortir de la liste (ils deviennent « nos » assets et tombent sous le point 2).
4. **Control Rig écrits par nous** : interdits pour l'instant (pas de besoin identifié) ; à rediscuter par un nouvel
   ADR si l'IK du corps entier en VR (ADR-0008) l'exige.

## Vérification automatique (extension proposée de `NoBlueprintLogic`)

- **Liste blanche** dans un fichier texte versionné (ex. `unreal/Config/EudoriaBlueprintWhitelist.ini`) : chemin de
  chaque asset d'Epic accepté + **empreinte SHA-1 du fichier `.uasset`** au moment de l'import. Le test échoue si un
  asset de la liste a changé (empreinte différente) ou a disparu.
- **Animation Blueprints** (`UAnimBlueprint`) hors liste blanche : le test vérifie (a) que la classe parente est une
  classe C++ de nos modules, (b) que le graphe d'événements ne contient aucun nœud (hors nœuds fantômes d'Unreal,
  déjà tolérés), (c) que chaque nœud du graphe d'animation appartient à la liste fermée du point 2, (d) que les
  graphes de transition ne contiennent qu'une lecture de variable et, au plus, un opérateur de comparaison.
- **Control Rig** hors liste blanche : refusés (point 4).
- **Tests du test** (comme aujourd'hui avec `NoBlueprintLogicDetectsFaultyBlueprint`) : un Animation Blueprint
  temporaire conforme passe ; le même avec un nœud « Print String » dans le graphe d'événements échoue ; un nœud
  hors liste dans le graphe d'animation échoue ; un asset de la liste blanche dont l'empreinte a changé échoue.

## Conséquences

- Le corps des avatars reste en C++ (le prototype montre que c'est faisable) ; un graphe d'assemblage reste possible
  plus tard pour des besoins riches (IK des pieds, couches), sans logique.
- Le visage MetaHuman fonctionne avec l'Animation Blueprint de post-traitement d'Epic, sans y toucher.
- La liste blanche doit être mise à jour à chaque montée de version du moteur ou de MetaHuman (empreintes) — à
  rapprocher de la condition C6 de l'ADR-0009 (technique non officielle à revérifier à chaque version).
- Aucun code n'est encore écrit dans Eudoria : l'extension du test se fera à l'étape qui intègre les avatars
  (proposition de découpage, plan § 14).
