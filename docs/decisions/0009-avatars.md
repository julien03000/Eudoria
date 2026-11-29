# ADR-0009 — Avatars

- **Statut :** Proposé — **brouillon**, complété au fil de la sous-étape 2.1 (évaluation), puis soumis au porteur
  pour acceptation en fin de 2.1
- **Date :** 2026-11-29 (création du brouillon)
- **Liée à :** ADR-0003 (client Unreal, règle des Animation Blueprints), ADR-0008 (première personne) ;
  plan `docs/plans/etape-02-1.md` ; recherche `docs/research/2026-11-avatars.md` ; ROADMAP étape 2

> Ce brouillon consigne les décisions **déjà prises** par le porteur pendant la 2.1. Les sections marquées
> « à compléter » le seront à la fin de l'évaluation (phases P et M), avant la demande d'acceptation.

## Contexte

L'avatar est unique et suit le joueur dans tous les mondes (vision). L'étape 2 évalue MetaHuman (Unreal 5.8) pour
le créer et le personnaliser **dans le jeu**. La phase R a montré que le mélange de visages officiel de MetaHuman
Creator n'est disponible que dans l'éditeur (code et licence « Engine Tools ») ; une voie non officielle (morphose
d'identité appliquée au visage dans le jeu) a été essayée au prototype P1 (plan § 13.7 et § 13.8).

## Décisions déjà prises

### 1. Visage : mélange dans le jeu, construit sur une bibliothèque de visages (porteur, 2026-11-29)
- Le visage du joueur est **un mélange de visages** préparés par nous (bibliothèque, au départ les **29 visages
  préréglés d'Epic**), réglé dans le jeu par des **morphoses d'identité** (ex. 60 % A + 40 % B).
- Le reste (corps, peau, yeux, cheveux, tenues) est réglable dans le jeu (Mutable), sous réserve des phases P3 à P6.
- **Solution de repli : compromis E** (visage choisi parmi la bibliothèque, **sans** mélange) si l'une des conditions
  ci-dessous bloque plus tard.
- Base de la décision : essai P1 à l'écran, 3 paires (Ada → Vivian, Kelvin → Lorenzo, Ada → Kelvin) à 0 / 40 / 60 /
  100 %, neutre, sourire, clignement, bouche, face et profil : forme progressive, expressions correctes avec le rig du
  visage de départ, cheveux / sourcils / cils sans flottement.

#### Conditions à vérifier avant l'acceptation finale de cet ADR
| # | Condition | Constat P1 | Où la vérifier |
|---|---|---|---|
| C1 | **Raccord du cou** : pas de déchirure du col / de trou entre tête et corps quand le cou change beaucoup | ⚠️ col du t-shirt déchiré (Ada → Kelvin, un peu Kelvin → Lorenzo). À la 1re personne (P2), trou au cou corrigé par une copie « cou seul » visible par soi (plan § 13.9), à rendre animée | solution pour le col (morphose du haut du corps ou contrainte au raccord) ; copie du cou animée (étape 4) |
| C2 | **Cheveux longs** sur un visage mélangé | P2 : cheveux longs OK à la 1re personne (masqués, ombre conservée) sur un visage **non** mélangé ; sur un visage mélangé : non testé | essai visuel type P1 avec Lorenzo comme visage de départ |
| C3 | **Expressions en mouvement** (animation réelle, pas seulement des poses fixes) | non testé | P2 / P6 |
| C4 | **LOD 1 à 7** : morphose présente et correcte sur tous les niveaux de détail | non testé (LOD0 seulement) | P3 / phase M |
| C5 | **Coût en performances** (mémoire des morphoses, temps de calcul, S1–S5) | non mesuré | phase M |
| C6 | **Risque « technique non officielle »** : la morphose d'identité n'est ni documentée ni garantie par Epic ; **à revérifier à chaque montée de version du moteur** (test visuel P1 rejoué) | accepté comme risque | à chaque montée de version (procédure à écrire) |

### 2. Nom affiché = pseudo (porteur, 2026-11-28, décision définitive)
Le nom affiché au-dessus de l'avatar est le **pseudo** du compte ; pas de nom d'affichage séparé.

## Licence (points relevés en phase R, porteur 2026-11-28)
1. Les outils de création de l'étape 10 seront **nos propres outils, dans le jeu**, jamais les outils de l'éditeur
   (« Engine Tools ») livrés aux joueurs.
2. **Interdiction d'entraîner ou de tester une IA** sur les MetaHumans (personnages, courbes d'animation, rendus
   imitant MetaHuman) — lien avec la section 10 de la vision.
3. **Redevance** sur les revenus des contenus vendus ou échangés par les joueurs (étapes 9 et 10).

## À compléter en fin de 2.1
- Options retenues et rejetées (A à E du plan § 6) avec raisons.
- Ce que le joueur personnalise ; ce que le noyau stocke (principe ; format exact à la sous-étape suivante).
- Coûts mesurés (phase M) ; LOD par plateforme (PC, VR, mobile).
- Où vivent les assets (LFS ou hors dépôt) ; risques restants (briques Expérimentales, bugs connus).
- Conséquences sur l'ADR-0003 (règle des Animation Blueprints, plan § 8.2).
