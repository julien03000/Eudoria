# ADR-0009 — Avatars

- **Statut :** **Accepté par le porteur le 2026-12-03** (proposé et complété le 2026-11-30). Les conditions encore ouvertes
  (LOD le plus bas qui redevient Ada, leviers de performance, RAM à 16 Go) sont **suivies en 2.3 à 2.7**
- **Date :** 2026-11-29 (création du brouillon), 2026-11-30 (complété)
- **Liée à :** ADR-0003 (client Unreal, règle des Animation Blueprints), ADR-0008 (première personne) ;
  plan `docs/plans/etape-02-1.md` ; recherche `docs/research/2026-11-avatars.md` ; ROADMAP étape 2

## Contexte

L'avatar est unique et suit le joueur dans tous les mondes (vision). L'étape 2 évalue MetaHuman (Unreal 5.8) pour
le créer et le personnaliser **dans le jeu**. La phase R a montré que le mélange de visages officiel de MetaHuman
Creator n'est disponible que dans l'éditeur (code et licence « Engine Tools ») ; une voie non officielle (morphose
d'identité appliquée au visage dans le jeu) a été essayée au prototype P1 (plan § 13.7 et § 13.8).

## Décisions

### 1. Visage : mélange dans le jeu, construit sur une bibliothèque de visages (porteur, 2026-11-29)
- Le visage du joueur est **un mélange de visages** préparés par nous (bibliothèque, au départ les **29 visages
  préréglés d'Epic**), réglé dans le jeu par des **morphoses d'identité** (ex. 60 % A + 40 % B).
- Le reste (corps, peau, yeux, cheveux, tenues) est réglable dans le jeu (Mutable), sous réserve des phases P3 à P6.
- **Solution de repli : compromis E** (visage choisi parmi la bibliothèque, **sans** mélange) si l'une des conditions
  ci-dessous bloque plus tard.
- Base de la décision : essai P1 à l'écran, 3 paires (Ada → Vivian, Kelvin → Lorenzo, Ada → Kelvin) à 0 / 40 / 60 /
  100 %, neutre, sourire, clignement, bouche, face et profil : forme progressive, expressions correctes avec le rig du
  visage de départ, cheveux / sourcils / cils sans flottement.

#### Conditions — état à l'acceptation (2026-12-03)
| # | Condition | État | Preuve (plan `etape-02-1.md`) |
|---|---|---|---|
| C1 | **Raccord du cou** | ✅ morphoses recalculées **sans le cou** (poids de peau des os du cou, recalage sur le cou) : plus de col déchiré ni de trou, même Kelvin / Lorenzo à 100 % ; à la 1re personne, copie « cou seul » visible par soi, **animée** (classe C++ du visage). Limite : le cou reste celui d'Ada | § 13.9, 13.11 (point 3) |
| C2 | **Cheveux longs** sur un visage mélangé | ✅ coiffure longue de Lorenzo (Creator) sur Lorenzo → Kelvin 0–100 %, afro (Mutable) sur Kelvin 100 % : les cheveux suivent. ⚠️ **cheveux en mouvement non testés** (physique coupée, voir C7) ; l'objet Mutable de l'exemple n'a pas de coiffure longue | § 13.11 (point 2), 13.12 |
| C3 | **Expressions en mouvement** | ✅ boucle d'expression d'Epic jouée sur un mélange à 3 visages et Kelvin 100 % : correct | § 13.12 |
| C4 | **Mélange sur tous les LOD** | ⚠️ visage Mutable à 4 LOD (= LOD 1/3/5/7 de Creator) : forme gardée aux LOD 0–2 ; **au LOD 3 (le plus bas, vu de loin) le visage redevient Ada** (morphose écrite dans le maillage mais non appliquée par Mutable, cause non établie) | § 13.12 |
| C5 | **Coût en performances** | voir « Coûts mesurés » ci-dessous | `docs/perf/2026-11-30-2.1-*` |
| C6 | **Technique non officielle**, à revérifier à chaque montée de version | accepté comme risque ; procédure : rejouer les autotests `-P3FaceShots`, `-P3LODShots`, `-P3ExprShots`, `-P3HairShots` et comparer les planches | — |
| C7 *(nouvelle, 2026-11-30)* | **Physique des cheveux** | ✅ **cause trouvée** : le solveur « Cosserat Rods » de l'afro de l'exemple explose (même sans Mutable) ; passée au solveur « Angular Springs », elle reste stable **avec la simulation**, à l'arrêt, en marchant et en courant. Coût : ~10 i/s à 10 avatars. Règle à proposer : vérifier le solveur de chaque coiffure ajoutée | § 13.11 (point 2), 13.13 |

### 1 bis. Ce que le prototype a établi (2.1, phase P et corrections)
- **Option retenue : A + mélange de visages** (MetaHuman + Mutable, l'exemple Mutable 5.8 d'Epic) : corps, tenues,
  coiffures générés **dans le jeu** par Mutable ; visage = Ada (visage de l'exemple) + **morphoses d'identité temps
  réel** vers les visages de la bibliothèque (Vivian, Kelvin, Lorenzo dans le prototype), **total toujours 100 %**.
  **Repli : compromis E** (visage choisi sans mélange). **Écartées** : B (MetaHuman Instances, expérimental, non
  nécessaire), C (corps non-MetaHuman : réalisme inférieur), D (générateur extérieur : licences, non testé).
- **Le joueur personnalise** (prototype) : parts du mélange de visages, coiffure, haut, bas, chaussures. Peau,
  couleurs et corps : non réglables dans l'objet de l'exemple (à construire, sous-étape 2.3 proposée).
- **Ce que le noyau stockera (principe)** : un **texte** court (JSON dans le prototype) : version du format,
  identifiant de l'objet Mutable, parts du visage, valeur de chaque option par son nom ; **rechargé à l'identique**
  (autotest P4). Le serveur devra valider noms, plages et total de 100 % (sous-étape 2.2 proposée).
- **Première personne (ADR-0008)** : tête et poils invisibles pour soi, ombre conservée, cou bouché ; marche et
  course (animations de la 1.7) ; mains naturelles au repos ; IK des mains par cibles simulées (test au casque à
  faire).
- **Temps de génération Mutable** (version empaquetée) : 0,6–0,9 s pour la première, **54 à 110 ms par option**,
  visage instantané (morphose temps réel).
- **Animation** : tout en C++ sauf l'Animation Blueprint de post-traitement d'Epic pour le visage → proposition de
  règle R1 dans l'**ADR-0010** (Accepté).

### Coûts mesurés (phase M, 16 Go, qualité Haute) — chiffres, sans conclusion
Détail : `docs/perf/2026-11-30-2.1-leviers-16go.md` (la phase M du matin, `…-avatars-16go.md`, est **faussée** par la
coiffure afro qui explosait et ne doit pas servir). Physique des cheveux coupée (C7). Images/s médianes, plus bas
segment (1 % les plus lents), parcours de la 1.7 :
| Scénario | Images/s | 1 % les plus lentes | GPU / fil de rendu (ms) |
|---|---|---|---|
| 0 avatar | 126 | 82 | 5,8 / 7,7 |
| 10 avatars, sans levier (2 passages) | 66 | 50 | 9,7 / 14,1 |
| 10 avatars, biais de LOD 1 + animation moins fréquente au loin (2 passages) | 75 | 49 | 8,7 / 13,0 |
| 10 avatars, + cheveux en cartes (1 passage) | 82 | 50 | 7,4 / 11,5 |
| 10 avatars, sans aucun poil (1 passage) | 92 | 69 | 7,1 / 10,7 |
| 10 avatars, **simulation des cheveux active** (après la correction C7) | 62 | 45 | 11,1 / 15,4 |
| **25 avatars de 3 à 40 m** (place publique), sans levier | 54 | 38 | 12,2 / 18,4 |
| 25 avatars, cartes au-delà de 8 m + biais de LOD 1 + URO | 56 | 42 | 11,8 / 17,5 |
| 30 avatars, mêmes leviers | 53 | 38 | 11,3 / 18,8 |
Part des poils dans le coût de 10 avatars : ~2,5 ms GPU et ~3 ms de fil de rendu ; ce qui limite est le fil de
rendu du processeur. Temps de génération Mutable : 54 à 110 ms par option (version empaquetée).

### Conditions ouvertes, suivies après l'acceptation
| Condition | Suivie en |
|---|---|
| C4 : au LOD le plus bas, le visage redevient Ada | 2.3 (contenu), 2.7 (LOD) |
| C5 : leviers de performance à choisir (critère E3) | 2.7 |
| RAM libre à 16 Go (1,0 Go au minimum mesuré, seuil 2 Go) | 2.3 à 2.7 |
| C6 : technique non officielle | à chaque montée de version |

### Où vivent les assets (décision du porteur, 2026-12-03)
Contenu MetaHuman / Mutable d'Epic **hors dépôt** avec recette et scripts de mise en place (comme les Megascans de
la 1.7) : plusieurs Go, non modifiés (hors morphoses), réinstallables ; **nos** assets (morphoses d'identité, objet
Mutable « Eudoria », réglages) dans le dépôt via Git LFS. Taille LFS à mesurer à la sous-étape 2.3.

### Risques restants
Solveur de cheveux « Cosserat Rods » instable en 5.8 sur l'afro de l'exemple (C7, contourné par le solveur « Angular Springs ») ; coût de la simulation des cheveux ; LOD le plus bas du visage (C4) ; technique de mélange non
officielle (C6) ; texture de peau toujours celle d'Ada (le mélange ne change que la forme) ; un seul corps
(féminin) dans l'objet de l'exemple ; dépendance à l'Animation Blueprint de post-traitement d'Epic (ADR-0010).

### 2. Nom affiché = pseudo (porteur, 2026-11-28, décision définitive)
Le nom affiché au-dessus de l'avatar est le **pseudo** du compte ; pas de nom d'affichage séparé.

## Licence (points relevés en phase R, porteur 2026-11-28)
1. Les outils de création de l'étape 10 seront **nos propres outils, dans le jeu**, jamais les outils de l'éditeur
   (« Engine Tools ») livrés aux joueurs.
2. **Interdiction d'entraîner ou de tester une IA** sur les MetaHumans (personnages, courbes d'animation, rendus
   imitant MetaHuman) — lien avec la section 10 de la vision.
3. **Redevance** sur les revenus des contenus vendus ou échangés par les joueurs (étapes 9 et 10).

## Conséquences sur l'ADR-0003
La règle « aucune logique Blueprint » est précisée pour l'animation par l'**ADR-0010** (règle R1, Accepté le 2026-12-03).
