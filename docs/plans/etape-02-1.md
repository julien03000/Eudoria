# Étape 2.1 — Évaluation de l'avatar : MetaHuman ou autre, et règle des Animation Blueprints

> Statut : **✅ plan validé par le porteur le 2026-11-28** (décisions au § 8.1.1). Phase R faite :
> `docs/research/2026-11-avatars.md` → **point de contrôle R**.
>
> Portée : **la seule sous-étape 2.1**. Le découpage du reste de l'étape 2 (stockage de l'avatar par le noyau, éditeur
> d'avatar, etc.) sera proposé **après** l'ADR-0009, parce qu'il en dépend.

## 1. Objectif et résultat

À la fin de la 2.1, on sait **avec quelle technologie** l'avatar d'EUDORIA est fabriqué, et ce choix est **prouvé sur
ton poste**, pas seulement lu dans une documentation. Trois livrables (détail au § 9) :

1. **ADR-0009 « Avatars »** : technologie retenue (MetaHuman ou une alternative), ce que le joueur peut personnaliser,
   ce que le noyau stocke, coût mesuré, limites connues.
2. **Précision de l'ADR-0003** sur les Animation Blueprints et Control Rig (règle « aucune logique Blueprint »).
3. **Ta décision sur le nom d'affichage** (libre, distinct du pseudo), notée dans la ROADMAP et l'ADR-0009 si besoin.

La 2.1 **ne livre pas** de fonctionnalité dans le client Eudoria : c'est une étude. Le prototype est **jetable** et
reste **hors du dépôt** (§ 4.2). Ce qui entre dans le dépôt : ce plan, les résultats de mesures (`docs/perf/`), l'ADR,
et éventuellement des scripts réutilisables.

## 2. Ce que j'ai déjà vérifié pour écrire ce plan (2026-11-28)

Sources officielles d'Epic lues aujourd'hui (liste datée au § 12). Elles donnent la **forme** du problème ; la
recherche (§ 4.1) les complétera.

| Point | Constat (source officielle) |
|---|---|
| **Mutable** (personnalisation de personnages à l'exécution) | **« Prêt pour la production » dans UE 5.8** (article Epic du 27/10/2026). Exemple officiel mis à jour sur Fab, avec un **MetaHuman complet** (préréglage « Ada ») piloté par Mutable. |
| Ce que l'exemple Mutable montre **à l'exécution** | Changer de **tenue** et de **coiffure** ; **un curseur de forme du corps** (mince → fort) avec **réajustement automatique des vêtements** ; **teinte de peau** ; **motifs de couleur** ; **décalcomanies** (tatouages, logos) ; suppression de la géométrie cachée sous les vêtements ; fusion de matériaux (moins d'appels de rendu). |
| Ce que l'article **ne mentionne pas** | **La forme du visage.** Aucune mention de sculpter ou de faire varier le visage à l'exécution. **C'est la question n° 1 du plan.** |
| **MetaHuman Instances** | Assemblage d'un MetaHuman **à l'exécution, dans une version empaquetée** (`UMetaHumanCharacterInstance`, `Assemble()`, `SetCharacterInstance()`) : choix de cheveux, vêtements, accessoires ; paramètres « après assemblage » (ex. couleur des cheveux, teintes de matériaux) présentés comme **adaptés à la personnalisation par le joueur**. **Statut : Expérimental** en 5.8. |
| **MetaHuman Creator** (sculpter le visage, corps paramétrique, peau) | Décrit uniquement comme un outil **de l'éditeur** (notes de version 5.8, API Python/Blueprint de l'éditeur depuis la 5.7). Rien dans les pages lues ne dit qu'il peut tourner **dans le jeu**. À confirmer (Q1). |
| **MetaHuman Crowds** | Foules de MetaHumans (Expérimental) : LOD gérés, personnages lointains en *Instanced Skinned Mesh*, cheveux convertis en « cartes ». Indique que les MetaHumans utilisent une **Animation Blueprint de « post-traitement »** (correctifs) — lien direct avec Q4. |
| Plateformes, LOD | 5.8 : précision de RigLogic (FP16 mobile / FP32 PC) et plage de LOD **réglables par plateforme** depuis le même asset. |
| **Licence** | MetaHuman fait partie de la **licence Unreal standard** (gratuit sous 1 M$ de revenus) ; utilisable « avec n'importe quel moteur » (metahuman.com/license). La FAQ a une entrée sur **l'IA** et une sur la **revente d'assets** : à lire en entier (Q8). Réponse d'Epic sur le forum (non officielle) : un créateur de personnages dans le jeu est permis, **sans laisser le joueur exporter** les assets. |
| Connu côté communauté | Bug signalé (forum, 5.8) : coiffures (« grooms ») invisibles dans un objet Mutable enfant ; correctif 5.8.x annoncé. À surveiller. |

**Conclusion provisoire :** avec MetaHuman en 5.8, on peut très probablement offrir au joueur **corps, peau,
cheveux, yeux (à vérifier), tenues** dans le jeu. Le **visage** est le point dur : il est fabriqué dans l'éditeur.
Si on ne peut pas le modifier dans le jeu, une solution réaliste est un **compromis** (le joueur choisit parmi des
visages préparés par nous, puis règle le reste) — c'est l'option E du § 6. Le prototype doit trancher.

## 3. Questions à trancher (de la plus risquée à la moins risquée)

| # | Question | Pourquoi c'est risqué | Comment on tranche |
|---|---|---|---|
| **Q1** | **Le joueur peut-il personnaliser un MetaHuman dans le jeu, et jusqu'où ?** Visage (forme : yeux, nez, mâchoire… ou seulement choix parmi des visages préparés), corps, peau, yeux, cheveux, pilosité, vêtements. Que permet **réellement** UE 5.8 : Mutable, MetaHuman Instances, mélange de visages (« DNA ») à l'exécution, cibles de morphose ? | C'est le cœur de la vision (avatar unique, personnalisé). Si le visage est figé, « unique » ne tient que par la combinaison des options. | Recherche (doc Epic, code source des plugins du moteur installé, exemple Mutable) **puis** prototype : chaque paramètre est testé **dans une version empaquetée**, pas dans l'éditeur. |
| **Q2** | **Vue à la première personne (ADR-0008)** : tête masquée pour le joueur seul, **ombre de la tête conservée**, pas de trou au cou ni d'yeux/dents/cils/cheveux qui flottent ; caméra aux yeux ; vêtements du haut (col, capuche) qui ne bouchent pas la vue. | Un MetaHuman est fait de plusieurs morceaux (visage, corps, cheveux, vêtements) ; masquer la tête proprement n'est pas garanti. | Prototype : caméra aux yeux, regarder ses pieds, ses mains, son ombre, devant un miroir/une autre caméra. Captures d'écran. |
| **Q3** | **Coût en performances** : 1 avatar local **toujours rendu** (corps entier) + N autres avatars à l'écran (5, 10, 20). Coût du **changement d'option** (temps de génération Mutable, pic de mémoire). | MetaHuman est lourd (visage animé, cheveux en mèches, textures 4K–8K). En 1.7, la limite était déjà le processeur. | Mesures (§ 4.3) dans **la scène de la 1.7**, même parcours, pour comparer à la référence (116 i/s en Haute). |
| **Q4** | **Animation Blueprints / Control Rig** : un MetaHuman **exige-t-il** des graphes Blueprint (ex. Animation Blueprint de post-traitement des correctifs, Control Rig du visage) ? Peut-on mettre **toute la logique en C++** (`UAnimInstance`) et ne garder que l'assemblage des poses dans le graphe ? Quelle vérification automatique (le test `Eudoria.Editor.NoBlueprintLogic` refuserait ces assets aujourd'hui) ? | Condition de l'étape 2 (ADR-0003, ADR-0008). Sans règle claire, soit on bloque MetaHuman, soit on laisse entrer de la logique non relisible. | Recherche + prototype : inventaire des graphes fournis par Epic, essai d'un `UAnimInstance` C++ avec graphe « d'assemblage seul », essai de la vérification automatique adaptée. → options proposées au § 8. |
| **Q5** | **IK du corps entier en VR** (ADR-0008) : le squelette retenu accepte-t-il un solveur d'IK du corps entier (outils standard d'Unreal) à partir de **3 points** (tête + 2 mains) ? | Gros travail d'animation, risque de confort en VR. | Prototype **sans casque** : cibles tête/mains simulées (bougées au clavier/souris) ; on vérifie que le corps suit de façon crédible et le coût. Pas de mise au point fine (étape 4). |
| **Q6** | **Déclinaison VR / mobile** : LOD bas disponibles, cheveux en cartes, textures réduites, coût de RigLogic en FP16. | ADR-0003 : contenu fait une fois, décliné par plateforme. | Recherche + mesure en LOD forcés (sur PC : on ne fait **pas** d'export Quest/Android, prévu fin d'étape 4). |
| **Q7** | **Taille des assets** et **où ils vivent** (Git LFS : quota gratuit 10 Gio, ADR-0005) : taille d'un jeu de base (corps, visages, cheveux, tenues) en source et **une fois empaqueté**. | Un MetaHuman en haute qualité pèse vite plusieurs Go ; le quota LFS serait épuisé. | Mesure des dossiers du prototype et de sa version empaquetée. → recommandation : dépôt, ou hors dépôt avec recette (comme en 1.7). |
| **Q8** | **Licence** : jeu distribué, créateur de personnages dans le jeu, **interdiction d'export** par le joueur, restrictions **IA** de la FAQ, contenus créés par la communauté (étape 10), éléments venant de Fab (licence de chaque élément). | Erreur coûteuse si on la découvre tard. | Lecture **intégrale** du CLUF Unreal (version 5.8) et de la FAQ MetaHuman ; résumé en clair dans l'ADR. Je ne suis pas juriste : les points douteux te seront signalés pour une question à Epic. |
| **Q9** | **Ce que le noyau stocke** : l'avatar peut-il se décrire par un **petit jeu de paramètres** (identifiants d'options + valeurs bornées), validé par le serveur, rejoué à l'identique sur un autre poste ? | Critère de validation de l'étape 2 (« je retrouve exactement le même avatar ») et principe « le serveur fait autorité ». Un visage sculpté dans l'éditeur ne se stocke pas comme ça. | Prototype : sérialiser la configuration (Mutable/Instances) en texte, la recharger dans une autre session, comparer (captures identiques). Format définitif : sous-étape suivante. |
| **Q10** | **Nom d'affichage** libre (accents, autres alphabets), distinct du pseudo. | Sosies d'alphabets (« а » cyrillique vs « a » latin), modération. Pas de risque technique pour l'avatar, mais décision attendue. | Options au § 8.3, ta décision. |

## 4. Méthode

Trois phases, chacune terminée par un **point de contrôle avec toi**. Si une phase montre que MetaHuman est hors jeu
(critère éliminatoire du § 5), on s'arrête là et on passe aux alternatives au lieu de continuer pour rien.

### 4.1 Phase R — Recherche (sans rien installer)
- Lire la documentation officielle d'Epic **pour la 5.8** (pages datées, version notée) : Mutable (dont « Mutable et
  MetaHumans », FAQ, coût à l'exécution), MetaHuman Instances / Collections / Palette, Crowds, LOD et plateformes,
  animation des MetaHumans (Animation Blueprint de post-traitement, Control Rig), IK Rig / IK du corps entier,
  CLUF Unreal et FAQ MetaHuman.
- Lire **le code source des plugins déjà installés** dans `E:\Epic Games\UE_5.8\Engine\Plugins` (Mutable, MetaHuman si
  présents) : ce qui est réellement disponible **dans le jeu** (modules « Runtime ») et ce qui n'existe que dans
  l'éditeur (modules « Editor »). C'est la preuve la plus fiable pour Q1, plus que les articles.
- Sources secondaires (forum, blogs) seulement pour repérer des bugs connus, toujours signalées comme telles.
- **Sortie :** une note `docs/research/2026-11-avatars.md` (ce qui est sûr, ce qui reste à prouver), et la liste
  exacte des téléchargements nécessaires (noms, tailles affichées par Fab/le lanceur). → **Point de contrôle R.**

### 4.2 Phase P — Prototype minimal jetable (hors dépôt)
- **Où :** un projet Unreal **séparé**, `E:\Dev\Proto\AvatarEval\` (hors du dépôt, sur E:). Le projet Eudoria
  (`unreal/`) n'est **pas touché**. Le prototype est supprimable à la fin (ta décision).
- **Base :** l'**exemple Mutable 5.8** d'Epic (Fab) avec son MetaHuman, + la scène de la 1.7 recopiée par
  `setup-render-test.ps1` (adapté pour accepter un autre projet cible) pour mesurer au même endroit.
- **Règles assouplies pour ce prototype jetable** : les Blueprints de l'exemple d'Epic sont utilisés **tels quels**.
  Le code que j'écris (caméra première personne, masquage de la tête, générateur de N avatars, mesure, sérialisation)
  est en **C++**, pour qu'il puisse être réécrit proprement dans Eudoria si on le garde.
- **Ce qu'il doit montrer** (une case par question) :
  1. un écran de personnalisation **minimal** dans le jeu (pas joli) : chaque paramètre possible (Q1) ;
  2. la vue à la première personne de l'ADR-0008 (Q2) ;
  3. un générateur de N avatars variés autour du joueur (Q3), avec LOD forcés (Q6) ;
  4. une configuration sauvegardée en texte et rechargée à l'identique (Q9) ;
  5. un essai d'IK tête + mains simulées (Q5) ;
  6. un `UAnimInstance` C++ branché sur le squelette MetaHuman (Q4).
- Chaque essai est fait **dans une version empaquetée** (Development), pas seulement dans l'éditeur.
  → **Point de contrôle P** : tu essaies toi-même la personnalisation et la vue à la première personne.

### 4.3 Phase M — Mesures
- **Même scène, même parcours, mêmes réglages** que la 1.7 (plein écran 1920 × 1080, qualité Haute, version empaquetée,
  `measure-render.ps1` adapté), PC au calme (programmes listés dans les résultats).
- **Scénarios :** S0 = scène sans avatar (référence, doit retrouver ~116 i/s) ; S1 = joueur seul, première personne ;
  S2 = joueur + 5 avatars ; S3 = joueur + 10 ; S4 = joueur + 20 (LOD automatiques) ; S5 = S3 en LOD bas forcés
  (approximation VR/mobile).
- **Mesures :** images/s (médiane, pire segment, 1 % les plus lentes), temps processeur (jeu, rendu) et GPU, mémoire
  vidéo, RAM utilisée et libre, **temps de génération** d'un changement d'option et pic mémoire pendant ce temps,
  taille du contenu source et empaqueté.
- **Sortie :** `docs/perf/2026-12-xx-2.1-avatars-16go.md`. Les mesures seront **refaites à 32 Go** avec la campagne 2
  (`docs/perf/README.md`).

## 5. Critères de choix (MetaHuman retenu ou écarté)

### 5.1 Éliminatoires (un seul « non » écarte MetaHuman, ou impose le compromis E)
| # | Critère |
|---|---|
| E1 | Dans une **version empaquetée**, le joueur peut au moins : choisir un visage, régler **corps, peau, yeux, cheveux, tenues** ; et le résultat est visiblement **différent** d'un joueur à l'autre. (Si le visage ne peut être que **choisi** parmi des préréglages, MetaHuman reste possible en option E — à toi de dire si c'est acceptable, § 8.1.) |
| E2 | Vue à la première personne conforme à l'ADR-0008 (tête masquée pour soi, ombre conservée, pas de trou). |
| E3 | Performances, scénario **S3 (joueur + 10)** en Haute : **≥ 60 i/s au pire segment, ≥ 45 pour le 1 % le plus lent**, mémoire vidéo ≤ 12 Go, ≥ 2 Go de RAM libre (mêmes seuils que la 1.7, proposés à nouveau — décision D3). |
| E4 | Licence compatible avec un jeu distribué, un créateur dans le jeu, et le modèle d'EUDORIA (pas d'export d'assets par le joueur). |
| E5 | L'avatar se décrit par un **petit jeu de paramètres** que le noyau peut stocker et valider (Q9). |
| E6 | Une règle Animation Blueprint **acceptable pour toi** existe (Q4, § 8.2). |

### 5.2 Critères pondérés (pour comparer les options restantes)
Liberté de personnalisation (visage surtout) · réalisme · coût en performances (S2–S4) · déclinaison VR/mobile (LOD,
FP16) · IK du corps entier · temps de génération d'un changement · taille des assets / LFS · effort de développement
pour un porteur seul · statut des briques (Production > Bêta > Expérimental) · pérennité (outil maintenu par Epic).

## 6. Alternatives comparées

| Option | Principe | À vérifier |
|---|---|---|
| **A. MetaHuman + Mutable** | Exemple officiel 5.8 (Production) : corps, peau, tenues, cheveux dans le jeu. | Visage (Q1), coût (Q3). Option de base de l'évaluation. |
| **B. MetaHuman Instances** (sans Mutable) | Assemblage à l'exécution (Expérimental) : options de cheveux/vêtements, paramètres de matériaux. | Statut Expérimental (« prudence à la livraison » selon Epic) ; moins riche que Mutable ? |
| **C. Mutable sur un corps non-MetaHuman** | Notre propre base (ex. squelette du mannequin Unreal, cibles de morphose pour le visage et le corps). | Réalisme du visage nettement inférieur ; mais visage **entièrement** modifiable par morphoses. |
| **D. Générateur extérieur** (ex. Character Creator de Reallusion, MakeHuman/MPFB) | Création hors Unreal, import. | Licence de **personnalisation dans le jeu** (souvent restreinte ou payante), qualité, intégration. Recherche seulement, pas de prototype sauf si A/E échouent. |
| **E. Compromis MetaHuman** | Visages **préparés par nous** dans MetaHuman Creator (une bibliothèque qui grandit) + tout le reste réglable par le joueur via Mutable ; éventuellement mélange entre visages si Q1 montre que c'est possible. | Taille de la bibliothèque (Q7), sentiment d'« avatar unique ». **Résultat le plus probable** si Q1 confirme que le visage ne se sculpte pas dans le jeu. |

Seules A (et donc E, qui en découle) sont prototypées d'emblée. B est essayée dans le même prototype si c'est simple.
C et D ne sont prototypées **que si** A/E échouent à un critère éliminatoire (nouveau point de contrôle avec toi).

## 7. Ce que tu feras à la main

| # | Où | Action | Quand |
|---|---|---|---|
| M1 | Lanceur Epic | Installer, si nécessaire, le **plugin MetaHuman** pour le moteur 5.8 (si Epic le distribue à part) — taille affichée par le lanceur, **sur E:** ; je te dis exactement quoi cocher | Début de P, après le point R |
| M2 | fab.com (ton compte) | Lire les licences et **ajouter à ta bibliothèque** : l'exemple **Mutable 5.8** et les éléments MetaHuman nécessaires (liste exacte donnée en fin de phase R, avec les tailles) | Début de P |
| M3 | Lanceur / Fab | Créer le projet `E:\Dev\Proto\AvatarEval` **à partir de l'exemple Mutable** (c'est une action du lanceur) | Début de P |
| M4 | Éditeur (prototype) | Si MetaHuman Creator demande une **connexion à ton compte Epic** (certains services en ligne : texture, auto-rig), te connecter toi-même | P, si nécessaire |
| M5 | Éditeur (prototype) | Éventuellement créer 2–3 visages dans MetaHuman Creator (option E) — je te guide pas à pas, ou je le fais par l'API Python de l'éditeur si elle le permet | P |
| M6 | Prototype empaqueté | **Essayer** : personnaliser, regarder son corps et son ombre, me dire ton ressenti (réalisme, « est-ce que c'est *mon* avatar ? ») | Point P |
| M7 | PC | Fermer les programmes (Chrome, Discord, Steam…) et **ne pas toucher le PC** pendant les mesures (~20–30 min) | Phase M |
| M8 | — | Décisions du § 8 et validation de l'ADR-0009 | Fin |

Je fais tout le reste : recherche, lecture du code du moteur, code C++ du prototype, scripts, empaquetage, mesures et
analyse, documents. Rien n'est installé ni téléchargé sans ton accord explicite sur la liste (tailles comprises).

## 8. Décisions

### 8.1 À prendre maintenant (avec ton OK sur ce plan)
| # | Question | Ma recommandation |
|---|---|---|
| D1 | Prototype dans un projet séparé hors dépôt (`E:\Dev\Proto\AvatarEval`) ? | **Oui** |
| D2 | Prototype basé sur l'exemple Mutable 5.8 d'Epic, avec ses Blueprints tels quels (projet jetable) ? | **Oui** |
| D3 | Seuils de performances du critère E3 (S3 = joueur + 10 avatars) | **Ceux du § 5.1** |
| D4 | As-tu un **casque VR** utilisable sur ce PC ? Sinon, IK testé avec des cibles simulées. | Simulé suffit pour la 2.1 |
| D5 | Le **compromis E** (visage choisi parmi des visages préparés, le reste réglable) est-il **acceptable a priori** pour toi, ou un visage sculptable dans le jeu est-il **indispensable** ? | À toi : ça change le poids du critère E1 |
| D6 | Durée maximale de l'évaluation avant de faire le point | **~4 sessions** (R : 1, P : 2, M : 1) |

### 8.1.1 Décisions du porteur (2026-11-28) — plan ✅ validé
- **D1, D2, D3, D6** : recommandations retenues.
- **D5** : **compromis E accepté** (visage choisi dans une bibliothèque de visages préparés, tout le reste réglable).
  Demande : vérifier **en priorité** si l'on peut **mélanger plusieurs visages dans le jeu** (ex. 60 % A + 40 % B),
  et **estimer le nombre de combinaisons** possibles.
- **D4** : le porteur a un **Meta Quest**. Au point P : proposer un **test réel** du corps à la première personne avec
  le casque relié au PC (Link ou Air Link), en plus des cibles simulées. **Lister d'abord ce qu'il faut installer**
  (taille, part sur C:) et **attendre l'accord** avant toute installation.
- **Nom affiché (§ 8.3)** : **décision définitive — le nom affiché est le pseudo**, pas de nom d'affichage séparé
  (ni N2 ni N3). Idée retirée de la ROADMAP ; à reprendre dans l'ADR-0009.
- Phase R lancée le 2026-11-28 ; arrêt au point de contrôle R.

**Point de contrôle R ✅ (2026-11-28)** — feu vert de la phase P, dans l'ordre P1 → P6 de la note de recherche (§ 10) :
- **P1 (mélange de visages) limité à ~1 session.** S'il échoue (cheveux qui flottent, expressions fausses) :
  **compromis E pur** (visages fixes), et passage direct à P2.
- Casque : **Meta Quest 3, relié par câble** (Link). Le suivi du corps propre au Quest 3 n'est pas utilisé
  (OpenXR standard).
- **Trois points de licence à inscrire dans l'ADR-0009 (section « Licence ») et dans la ROADMAP** (fait le 2026-11-28
  pour la ROADMAP : étapes 9 et 10, chantier transverse « Intelligence artificielle ») :
  1. outils de création de l'étape 10 = **nos propres outils, dans le jeu**, jamais ceux de l'éditeur (« Engine
     Tools ») ;
  2. **interdiction d'entraîner ou tester une IA** sur les MetaHumans (personnages, courbes d'animation, rendus
     imitant MetaHuman) — lien avec la section 10 de la vision ;
  3. **redevance** sur les revenus des contenus vendus/échangés par les joueurs (étapes 9 et 10).
- Téléchargements Fab : le porteur est guidé (T1, puis T2/T3 si nécessaire), **tailles données avant l'import**.

### 8.2 À prendre en fin de 2.1 : la règle des Animation Blueprints (précision de l'ADR-0003)
Options que je présenterai, avec ce que le prototype aura montré :
- **R1 — « Graphe d'assemblage seulement »** : toute la logique (états, transitions, calculs, IK cibles) dans une classe
  C++ dérivée d'`UAnimInstance` ; le graphe d'animation ne fait qu'**assembler des poses** à partir de variables
  calculées par le C++ ; pas de graphe d'événements. Les assets fournis par Epic (post-traitement MetaHuman, Control
  Rig du visage) sont acceptés **tels quels** sur une **liste blanche** nommée, non modifiés. Le test
  `NoBlueprintLogic` est étendu pour vérifier cette règle. *(Recommandation probable.)*
- **R2 — Tout en C++** (nœuds d'animation C++, comme en 1.7), sans graphe : le plus strict, mais probablement
  incompatible avec les correctifs MetaHuman et coûteux en effort.
- **R3 — Graphes libres pour l'animation** : plus simple, mais logique non relisible par moi en texte ; contraire à
  l'esprit de l'ADR-0003.

### 8.3 À prendre pendant la 2.1 : le nom d'affichage
- **N1 — Pas de nom d'affichage pour l'instant** : le pseudo (ASCII, unique) reste le seul nom, affiché au-dessus de
  l'avatar. Rien à faire.
- **N2 — Nom d'affichage libre dès l'étape 2** : Unicode, non unique, toujours montré **avec** le pseudo (ex.
  « Élodie (@elodie42) ») ; contrôle des sosies (règles Unicode UTS #39 : mélanges d'alphabets, caractères invisibles),
  longueur, liste de mots interdits ; modération à prévoir.
- **N3 — Reporter à l'étape 8** (systèmes sociaux), où la modération et les signalements seront traités de toute façon.

**Ma recommandation : N3** (garder N1 d'ici là) : le nom d'affichage n'a pas de lien technique avec l'avatar, et sans
modération il ouvre la porte à l'usurpation (sosies). La ROADMAP le noterait à l'étape 8.

## 9. Ce qui sortira de la 2.1
1. **`docs/decisions/0009-avatars.md`** (« Proposé », puis « Accepté » par toi) : option retenue et rejetées avec
   raisons ; ce que le joueur personnalise ; ce que le noyau stocke (principe ; le format exact est pour la
   sous-étape suivante) ; coûts mesurés ; LOD par plateforme ; licence en clair ; où vivent les assets (LFS ou hors
   dépôt) ; risques restants (briques Expérimentales, bugs connus) ; **nom affiché = pseudo** (décision définitive
   du 2026-11-28) ; **section « Licence » avec les trois points du § 8.1.1** (outils dans le jeu, pas d'IA entraînée
   sur les MetaHumans, redevance sur les contenus des joueurs).
2. **ADR-0003 précisé** : règle des Animation Blueprints / Control Rig (option R1, R2 ou R3 choisie par toi) et sa
   vérification automatique ; point ouvert fermé.
3. **Nom d'affichage** : ta décision (N1, N2 ou N3) notée dans la ROADMAP (et l'ADR-0009 si N2).
4. `docs/research/2026-11-avatars.md` (phase R), `docs/perf/2026-12-xx-2.1-avatars-16go.md` (phase M).
5. **Proposition de découpage du reste de l'étape 2** (2.2, 2.3…), à valider par toi.
6. `PROGRESS.md`, `ROADMAP.md`, `ARCHITECTURE.md` (si l'avatar change la structure prévue) et `CLAUDE.md`
   (« Stack technique ») à jour après acceptation.

**« Terminé » pour une étude :** le prototype a été lancé en version empaquetée et chaque question a une réponse
prouvée (capture, mesure ou extrait de code du moteur) ou marquée « non prouvé » ; les scripts éventuellement gardés
dans le dépôt ont des tests ; commits faits et envoyés.

## 10. Risques

### 10.1 Liés à tes 16 Go de RAM (32 Go prévus)
- **Éditeur + MetaHuman Creator + Mutable** : l'éditeur seul a déjà demandé beaucoup en 1.7 (fichier d'échange à
  14,7 Go). MetaHuman Creator (synthèse de textures, ajustement du corps) et la **compilation d'un objet Mutable**
  sont gourmands → risque de **plantage par manque de mémoire** ou de forte lenteur. Parades : un seul gros programme
  ouvert (fermer Chrome, Discord…), textures de travail en 2K/4K au lieu de 8K, compilation des shaders limitée par un
  réglage utilisateur (comme UBT), fichier d'échange sur E: déjà en place.
- **Empaquetage** du prototype (shaders des MetaHumans, cheveux) : long et lourd → lancé en arrière-plan, éditeur fermé.
- **Mesures biaisées** : à 16 Go, la RAM peut limiter avant le GPU (surtout S4) ; c'est justement ce qu'on veut savoir,
  mais les conclusions seront **revues à 32 Go** (campagne 2). Si un scénario est bloqué uniquement par la RAM, je le
  signale comme tel plutôt que d'écarter MetaHuman pour ça.
- **Si un plantage par manque de mémoire bloque une phase** : je m'arrête et je te demande (attendre les 32 Go ou
  réduire le scénario), je ne contourne pas en silence.

### 10.2 Autres
- **Q1 négative** (visage non modifiable dans le jeu) : probable ; option E prévue, et D5 te demande ton avis d'avance.
- **Briques Expérimentales** (Instances, Crowds) : risque de changement ou d'abandon ; l'ADR ne s'appuiera sur elles
  que si rien de « Production » ne fait l'affaire.
- **Bugs de la 5.8** (ex. coiffures invisibles dans un objet Mutable enfant, correctif annoncé) : notés, contournés
  dans le prototype si possible.
- **Tailles de téléchargement** (exemple Mutable, MetaHumans de Fab) : inconnues avant la phase R ; plusieurs Go
  probables ; caches Fab et lanceur déjà sur E: (`E:\Dev\FabCache`, `E:\Dev\EpicVaultCache`). Contrôle de C:
  avant/après.
- **Documentation d'Epic rendue en JavaScript** : certaines pages ne se lisent qu'avec un navigateur ; je les lis dans le
  navigateur intégré, et le code source du moteur reste la référence en cas de doute.
- **Licence** : je ne suis pas juriste ; les points douteux te seront signalés pour une question à Epic.

## 11. Commits prévus (petits, sur `etape-02-avatars`)
1. `docs(plans): plan for sub-step 2.1 (avatar evaluation)` — ce fichier (+ PROGRESS)
2. `docs(research): avatar technology research for UE 5.8` → **point de contrôle R**
3. (éventuel) `feat(tools): let setup-render-test.ps1 target another project` (+ test) → phase P
4. `docs(perf): avatar measurements on the owner's PC (16 GB)` → phase M
5. `docs(adr): ADR-0009 avatars (proposed)` + `docs(adr): ADR-0003 animation blueprint rule (proposed)`
6. Après tes décisions : `docs(adr): accept ADR-0009 and the ADR-0003 rule` + ROADMAP / PROGRESS / CLAUDE.md

Le code du prototype n'est **pas** commité (hors dépôt).

## 12. Sources consultées (2026-11-28)
- Epic, *L'exemple Mutable pour la personnalisation des personnages à l'exécution est désormais mis à jour pour
  l'UE 5.8 !*, 27/10/2026 — https://www.unrealengine.com/news/mutable-sample-for-runtime-character-customization-now-updated-for-ue-5-8
- Epic, *MetaHuman 5.8 Release Notes* (doc 5.8) — https://dev.epicgames.com/documentation/metahuman/metahuman-5-8-release-notes-in-unreal-engine
- Epic, *MetaHuman Instances in Unreal Engine* (doc 5.8, Expérimental) — https://dev.epicgames.com/documentation/metahuman/metahuman-instances-in-unreal-engine
- Epic, *MetaHuman Crowds* (Expérimental) — https://dev.epicgames.com/documentation/metahuman/metahuman-crowds-in-unreal-engine
- Epic, *Licence MetaHuman* (FAQ non dépliée : à lire en phase R) — https://www.metahuman.com/license
- Epic, *MetaHuman 5.7 is now available* (API Python/Blueprint de l'éditeur) — https://www.metahuman.com/releases/metahuman-5-7-is-now-available
- Source secondaire : forum Epic, *MetaHuman EULA: permitted use in UE title's character customization system?* —
  https://forums.unrealengine.com/t/metahuman-eula-permitted-use-in-ue-titles-character-customization-system/482221
- Source secondaire : forum Epic, bug des coiffures dans un objet Mutable enfant (5.8) —
  https://forums.unrealengine.com/t/5-8-mutable-hairstrandsmutable-grooms-in-child-extension-customizable-objects-render-invisible-passthrough-object-fails-to-resolve/2743429
- À lire en phase R (pages qui ne s'affichaient pas sans navigateur) : *Using Mutable and MetaHumans*, *Mutable FAQ*,
  *Mutable resource usage at runtime*, CLUF Unreal (https://www.unrealengine.com/eula/unreal).

## 13. Phase P — réalisation (en cours)

### 13.1 Projet du prototype (2026-11-28)
- Créé par le porteur depuis Fab (**Mutable Sample**, Epic, licence standard de Fab) dans `E:\Dev\Proto\AvatarEval`
  (taille non relevée avant le téléchargement).
- **Taille sur le disque : 7,6 Go** (Content 3,8 Go, DerivedDataCache fourni 3,7 Go, Binaries 62 Mo, Source C++ 42 Ko).
  Le lanceur garde **une copie du téléchargement** dans `E:\Dev\EpicVaultCache` (**7,6 Go**, supprimable plus tard,
  décision du porteur). E: : −15,4 Go au total.
- **C: : 65 681 Mo libres avant, 65 669 Mo après → −12 Mo** (négligeable ; rien d'écrit sur C: par le téléchargement).
- Projet C++ (module `MutableSample`), plugins actifs : Mutable, HairStrandsMutable, MutableClothing, RigLogic,
  HairStrands, GameFeatures… (pas les plugins MetaHuman Creator).

### 13.2 Contenu MetaHuman de l'exemple
- **Un seul visage MetaHuman** : `MetaHumans/Head/SKM_MH_Female_FaceMesh` (+ DNA), **4 LOD** (19 283 / 4 067 / 903 /
  243 sommets ; l'archétype du moteur en a 8, LOD0 = 34 657), **0 morphose** (expressions entièrement par les os du
  rig, RigLogic), Animation Blueprint de post-traitement `ABP_Face_PostProcess`, DNA rangé dans `DNAAssetUserData`.
  **~41 Mo par visage** (maillage 7 Mo, DNA 5 Mo, textures « cuites » 29 Mo).
- Un corps féminin, **5 catégories de vêtements** (haut, bas, chaussures…), **2 coiffures MetaHuman** (Afro, Cornrows,
  avec sourcils, cils, duvet) liées au maillage du visage ; menu de personnalisation (`DatalessCustomization`).
- Le personnage **non MetaHuman** de l'exemple (`Character/CO_Character_Head`) a, lui, un visage réglable par
  morphoses (menton, yeux, lèvres, nez × 3) : c'est l'option C du § 6, montrée par Epic.
- **T2 (ressources MetaHuman de Fab : vêtements, coiffures) : pas nécessaire** pour P1 à P6.

### 13.3 P1 — mélange de visages : état
- **P1a fait** (éditeur sans affichage, script jetable `E:\Dev\Proto\AvatarEval\Scripts\p1_inspect_face.py`) :
  résultats ci-dessus. Point favorable : **aucune morphose d'identité** dans le rig du visage → un mélange n'a que la
  forme neutre et la position neutre des os à combiner (pas de correctifs par morphose propres à chaque visage).
  Les coiffures sont liées au maillage du visage (100 points d'interpolation) : leur comportement sur un visage
  déformé reste **le** risque, à voir à l'écran.
- Fonctions Python de l'éditeur disponibles : classes `DNAAsset`, `DNAAssetUserData`, `DNAImporterLibrary` ; **pas** de
  module Python `dnacalib` → le calcul du DNA mélangé se fera en **C++** (DNACalib, module jeu), comme prévu au § 3 de
  la note de recherche.
- **Bloqué** : il faut un **deuxième visage**, et pour cela deux prérequis (§ 13.4), à valider par le porteur.

### 13.4 Prérequis découverts, à valider avant tout téléchargement
| # | Quoi | Nécessaire ? | Taille | Où |
|---|---|---|---|---|
| C1 | **MetaHuman Creator Core Data** (option du moteur 5.8 dans le lanceur) | **Oui** : sans elle, MetaHuman Creator est « très limité » (message du moteur) ; le dossier `MetaHumanCharacter/Content/Optional` qu'il vérifie est **absent** | **Affichée par le lanceur** (Options du moteur), inconnue ici | Moteur, **E:** |
| T3a | **Dean** — préréglage MetaHuman modifiable (`.mhpkg`), éditeur tiers *anivoramedia*, **gratuit**, licence standard de Fab, UE 5.6–5.8, « utilisation avec IA : non » | Oui (visage n° 2) | **428,79 Mo** (fiche Fab) | `E:\Dev\_downloads\metahuman` |
| T3b | Visage n° 3 : **créé à partir de Dean dans MetaHuman Creator** (nez, mâchoire, yeux modifiés) | Oui (paire A/B de même assemblage) | 0 téléchargement (≈ 40–150 Mo une fois assemblé, estimation) | Prototype |
| M4 | Connexion à ton **compte Epic** dans l'éditeur pour le **rig automatique** (service en ligne d'Epic, `FAutoRigServiceRequest`) | Oui, à l'assemblage | — | — |

Autres préréglages gratuits vus (non retenus pour l'instant) : *Mason* 48,38 Mo, *Petra* 1,34 Go (prix à vérifier sur
la fiche : le filtre « gratuit » de Fab les affiche, mais la fiche montre aussi des articles payants du même éditeur).

### 13.5 Accords du porteur (2026-11-29)
- **C1 accepté** : MetaHuman Creator Core Data, **5,753 Go** (taille affichée par le lanceur), installé avec le moteur sur E:.
- **T3a accepté** : Dean (428,79 Mo), téléchargé dans `E:\Dev\_downloads\metahuman`.
- Espace libre avant installation : **C: 64 956 Mo** (déjà −713 Mo depuis la veille, sans lien avec nos outils : rien
  n'a tourné entre-temps), E: 802 857 Mo.

### 13.6 Vérifications après installation (2026-11-29)
- **Core Data installée sur E:** : `E:\Epic Games\UE_5.8\Engine\Plugins\MetaHuman\MetaHumanCharacter\Content\Optional`,
  **5,8 Go** (Animation, Body, BodyTextures, Clothing, DCC, Grooms, Migration, **Presets**, TextureSynthesis). Moteur :
  37 Go au total.
- **C: : 66 636 Mo libres après, contre 64 956 avant → +1 680 Mo** (place rendue par Windows ; l'installation n'a rien
  pris sur C:).
- **Dean : aucun fichier trouvé** (ni dans `E:\Dev\_downloads\metahuman`, ni dans `Téléchargements`, ni ailleurs sur C:
  ou E:) : il a sans doute été seulement **ajouté à la bibliothèque Fab** (le registre `FabLibrary` du lanceur a changé
  à 01:34). **Plus nécessaire** : la Core Data contient **29 visages préréglés d'Epic** (Ada, Aera, Aoi, Asha, Bo,
  Bruce, Cameron, Celeste, Dominic, Etta, Grace, Isaiah, Jelena, Jorge, Kelvin, Lani, Lorenzo, Mateo, Mikel, Omari,
  Orlando, Sook-ja, Sunita, Trey, Tuya, Victor, Vivian, Walter, Zuri ; 260 Mo). Visages d'Epic = pas de dépendance à
  un éditeur tiers.
- API Python de MetaHuman Creator (exemples fournis par Epic dans le plugin) : création d'asset, **rig automatique
  « joints seulement »** (service en ligne), assemblage `OPTIMIZED` / `MEDIUM`, et **coefficients du modèle de visage**
  (`get_face_model_coefficients` / `set_face_model_coefficients`) : le visage de Creator est un **modèle paramétrique**.
  Utile pour P1 : le « vrai » mélange 60/40 de Creator (coefficients mélangés dans l'éditeur) servira de **référence**
  pour juger le mélange fait dans le jeu.
- Plugins MetaHuman Creator activés **dans le prototype seulement** (`AvatarEval.uproject`, copie d'origine gardée).

### 13.7 P1 — résultats intermédiaires (2026-11-29)
**Fabrication des visages (scripts jetables dans `E:\Dev\Proto\AvatarEval\Scripts`)**
- Deux visages d'Epic copiés depuis la Core Data (**Ada**, **Vivian**), **rig automatique « joints seulement »** et
  **textures 2K** demandés au service en ligne d'Epic (connexion au compte Epic acceptée sans incident), puis
  **assemblés** (pipeline « UE Cine », qualité « Medium »).
- Écarts trouvés : en mode script sans fenêtre (commandlet), l'assemblage **échoue toujours** (textures « cuites » par
  le *Texture Graph*, qui a besoin de l'éditeur complet), même avec le rendu hors écran. **Solution : lancer l'éditeur
  complet avec le script** (fenêtre ouverte quelques minutes, fermée seule). Le premier lancement du mélange n'avait
  pas enregistré les assets assemblés (sauvegarde ajoutée).
- Tailles : visage assemblé « Cine » **345–417 Mo** (dont coiffures) + dossier commun 285 Mo ; assets « Character »
  ~107 Mo chacun ; prototype : **9,5 Go** au total. Mémoire : pic **~6,6 Go** (commandlet), sans souci avec 16 Go.
  C: : 66 602 Mo libres (stable).

**Mesures**
| Mesure (LOD0, 33 845 sommets, positions centrées) | RMS | Max |
|---|---|---|
| **Même topologie** Ada / Vivian | ✅ oui (33 845 = 33 845) | |
| Ada ↔ Vivian | 3,41 mm | 16,0 mm |
| Mélange « Creator » 60/40 (coefficients mélangés dans l'éditeur) ↔ Ada | 0,93 mm | 4,5 mm |
| Mélange « Creator » 60/40 ↔ **mélange linéaire des sommets** 60/40 (ce que ferait une morphose dans le jeu) | 1,00 mm | 5,5 mm |

**Lecture**
- ✅ Tous les visages MetaHuman ont **la même topologie** → une morphose « Ada → Vivian » est techniquement possible.
- ⚠️ Le mélange linéaire **n'est pas** le mélange de Creator : Creator ne mélange pas les sommets en ligne droite
  (le visage 60/40 de Creator est plus proche d'Ada que le mélange linéaire). Un visage mélangé dans le jeu sera donc
  **un visage différent** de celui que Creator aurait produit, mais lisse et cohérent (même maillage). Est-il crédible ?
  → seulement **à l'écran**.
- 🔶 Coiffures : elles sont liées au visage par triangles ; les sourcils et cils MetaHuman suivent déjà les morphoses
  d'expression des rigs « avec morphoses » d'Epic → **bon espoir** qu'elles suivent une morphose d'identité, **non
  vérifié**.
- ❓ Expressions : le rig (positions des os) doit être mélangé aussi (DNACalib, C++) ; **non vérifié**.
- Le mélange **dans l'éditeur** (coefficients) marche parfaitement : on peut donc aussi **pré-fabriquer** des visages
  mélangés hors jeu (bibliothèque agrandie à moindre effort : ~1 visage = 1 script de ~4 min), à défaut du mélange
  dans le jeu.

**Reste pour conclure P1 (essai visuel, C++ dans le prototype)** : outil éditeur qui crée la morphose « Ada → Vivian »
sur le visage d'Ada ; à l'exécution, poids 0 / 40 / 60 / 100 %, rig mélangé par DNACalib, expressions (sourire,
clignement, bouche) et coiffure ; comparaison avec le visage « Creator » 60/40. Estimation : **~1 session de plus**.

### 13.8 P1 — essai à l'écran (2026-11-29, session de prolongation accordée par le porteur)
**Consigne du porteur** : une seule session de plus ; tester neutre, sourire, clignement, bouche, cheveux, sourcils et
cils sur 2–3 paires à 0 / 40 / 60 / 100 % ; captures pour qu'il juge lui-même. Si les cheveux flottent ou si les
expressions sont fausses → **compromis E** (bibliothèque de visages fixes, 29 visages d'Epic au départ), puis P2.

**Montage (script jetable `E:\Dev\Proto\AvatarEval\Scripts\p1_screen.py`, rien n'est enregistré dans les assets)**
- Deux visages de plus assemblés comme les premiers : **Kelvin**, **Lorenzo** (~4 min chacun, rig automatique d'Epic).
- Morphose d'identité « A → B » ajoutée au maillage du visage A (LOD0, 33 845 sommets, même topologie), calculée par
  Geometry Script (positions de B recentrées sur A). **Le squelette et le rig RigLogic restent ceux de A** (pas de DNA
  mélangé : c'est le cas le plus simple et le plus défavorable pour les expressions).
- Expressions jouées par de petites animations de courbes lues par RigLogic : sourire (77 courbes de la pose « Happy »
  d'Epic), clignement (`eyeBlinkL/R` = 1), bouche (`jawOpen` = 0,6).
- Captures en mode **Play** (dans le monde de l'éditeur, l'animation du visage ne tourne pas), face et profil,
  1000 × 1000 : **128 images en 4 min**, aucune erreur. Planches : `Saved\P1Screen\planches\` (6 fichiers).

| Paire | Écart A ↔ B (RMS / max) | Remarque |
|---|---|---|
| Ada → Vivian | 3,4 / 16 mm | proches ; référence « Creator 60 % » incluse |
| Kelvin → Lorenzo | 6,9 / 39 mm | nez, sourcils, mâchoire nettement différents |
| Ada → Kelvin | 8,8 / 34 mm | cas extrême (femme → homme) |

**Ce que montrent les captures (mon avis ; le verdict revient au porteur)**
- ✅ La forme du visage change **progressivement et sans défaut** de 0 à 100 % ; à 100 %, le profil (nez, front,
  menton) rejoint bien celui du visage cible.
- ✅ **Expressions** : sourire, clignement (paupières bien fermées) et bouche ouverte restent **correctes à tous les
  poids**, même à 100 % sur la paire extrême, avec le rig de A.
- ✅ **Cheveux, sourcils, cils, barbe de trois jours** : ils suivent la nouvelle forme (racine des cheveux, arcade) ;
  **aucun cheveu qui flotte** vu, de face comme de profil.
- ⚠️ **Raccord du cou** : quand le cou change beaucoup (Ada → Kelvin, un peu Kelvin → Lorenzo), le **col du t-shirt se
  déchire** (le corps, lui, n'est pas déformé). À traiter par une morphose du haut du corps ou une contrainte au raccord.
- ⚠️ **Peau** : seule la forme change ; couleur, pores et texture restent ceux de A (mélanger les textures est un autre
  sujet).
- ⚠️ Mélange linéaire ≠ mélange Creator (1 mm RMS, § 13.7) : sur la planche Ada → Vivian, 60 % et « Creator 60 % » sont
  très proches à l'œil.
- **Non testé** : coiffures longues sur un visage déformé (seulement coiffures courtes : boucles d'Ada, dégradé de
  Kelvin), expressions **en mouvement** (seulement des poses fixes), LOD 1 à 7 (morphose sur LOD0 seulement), VR.

**Décision attendue du porteur** : poursuivre le mélange dans le jeu (morphoses) ou passer au compromis E, puis P2.

**Décision du porteur (2026-11-29)** : **mélange de visages dans le jeu, construit sur la bibliothèque de visages** ;
le compromis E devient la **solution de repli** si un point bloque plus tard. Conditions à vérifier avant
l'acceptation finale, notées dans le brouillon `docs/decisions/0009-avatars.md` : raccord du cou, cheveux longs,
expressions en mouvement, LOD 1 à 7, coût en performances (phase M), risque « technique non officielle, à revérifier
à chaque montée de version du moteur ». Suite : **P2** (première personne).

### 13.9 P2 — première personne (2026-11-29)
**Code (C++, prototype, `Source/MutableSample/P2FirstPersonCharacter.*`)** : personnage `AP2FirstPersonCharacter`
(+ mode de jeu `AP2GameMode`) qui crée le MetaHuman assemblé choisi (`-P2Avatar=Nom`, Lorenzo par défaut) et
l'attache à sa capsule ; caméra **entre les deux yeux**, accrochée à l'os `head` (position), orientée par la souris ;
déplacements ZQSD/WASD ; touche **V** = vue extérieure. Carte `/Game/P2/P2_FirstPerson` (gabarit d'Epic). Captures
par script (`Scripts/p2_screen.py`, mode Play, 8 vues par avatar, Lorenzo et Ada). Compilation : 0 erreur
(Smart App Control désactivé, aucun blocage).

**Masquage de la tête (ADR-0008)** : le visage et **tout ce qui y est attaché** (cheveux, sourcils, cils, barbe) sont
« invisibles pour leur propriétaire » (`SetOwnerNoSee`) mais **projettent toujours leur ombre** (`SetCastHiddenShadow`).

| Vérification | Résultat |
|---|---|
| Tête invisible pour soi, visible de l'extérieur | ✅ (touche V : tête, cheveux et barbe visibles) |
| Ombre de la tête conservée, **cheveux longs compris** | ✅ (Lorenzo : silhouette des cheveux longs dans l'ombre ; Ada : boucles) |
| **Trou au cou** en regardant à la verticale | ❌ puis ✅ : sans correction, on voit **l'intérieur du col** (le cou fait partie du maillage du visage, masqué). **Correction** : une **copie du maillage du visage visible seulement par soi, sans ombre, os `head` masqué** (`HideBoneByName`) : seul le cou reste et bouche le trou. |

**Limites constatées**
- La copie « cou » est **dans sa pose de repos** : elle suit le corps tant que le cou n'est pas animé. Une copie qui
  suit la pose d'un autre composant (« leader pose ») **ne peut pas masquer d'os** (vérifié dans le code du moteur,
  `ShouldUpdateBoneVisibility`) : avec un corps animé (étape 4), il faudra un graphe d'animation qui **copie la pose**
  (« Copy Pose From Mesh », compatible avec la règle R1 du § 8.2). Coût : un maillage de visage de plus, pour le
  joueur local seulement (à mesurer en phase M).
- Le corps reste en **pose A** (aucune animation) ; la tête ne s'incline pas quand on regarde vers le bas (la caméra
  tourne sur place) : sujets de l'étape 4 et de P5/P6.
- Cheveux longs sur un visage **mélangé** (condition C2 de l'ADR-0009) : non testé ici (P2 utilise des visages non
  mélangés, la morphose de P1 n'étant pas enregistrée).
- Essai fait en mode Play et en jeu lancé depuis l'éditeur (`-game`), **pas encore en version empaquetée**
  (prévu au point de contrôle P, avec P3).

**Pour essayer toi-même** (fenêtre 1280 × 720, souris pour regarder, ZQSD pour marcher, V pour la vue extérieure,
Échap puis Alt+F4 pour quitter ; remplacer `Lorenzo` par `Ada`, `Vivian`, `Kelvin` ou `Mix60`) :
`& "E:\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe" "E:\Dev\Proto\AvatarEval\AvatarEval.uproject" /Game/P2/P2_FirstPerson -game -windowed -resx=1280 -resy=720 -P2Avatar=Lorenzo`

### 13.10 Session autonome du 2026-11-30 (porteur absent) — P3, P4
**Avant de commencer** : RAM libre 8,06 Go avant et après le nettoyage (`wsl --shutdown`, `dotnet build-server
shutdown` ; aucun reste de compilation Unreal, Chrome fermé) ; RobloxPlayerBeta ouvert, non touché (hors liste).
C: 64,8 Go libres, E: 764,6 Go.

**P3a — objet Mutable avec mélange de visages**
- Le MetaHuman de l'exemple Mutable **est Ada** (écart de 0 mm avec notre Ada assemblée) et son visage a la topologie
  des LOD 1/3/5/7 de nos visages Creator (19 283 / 4 067 / 903 / 243 sommets).
- **3 morphoses d'identité enregistrées** sur `SKM_MH_Female_FaceMesh`, **sur ses 4 LOD** : `ID_Vivian`, `ID_Kelvin`,
  `ID_Lorenzo` (écarts RMS 3,5 / 8,7 / 10,2 mm au LOD0). Copie d'origine gardée dans `%TEMP%`.
- `CO_MH_Female` : option **morphoses temps réel** activée (outil C++ `UP3EditorLibrary`, appelé par
  `Scripts/p3_setup.py`) ; le visage y est un **paramètre de maillage** : Mutable reprend alors automatiquement toutes
  les morphoses du maillage de référence (code de Mutable). Compilation de l'objet : 1,4 s.
- Options Mutable de l'exemple : **coiffure** (tresses / afro), **haut**, **chaussures**, **bas** (avec / sans). Pas de
  couleur de peau ni de corps réglables dans cet objet (le corps est un paramètre de maillage sans choix).

**P3b — écran de personnalisation + première personne (C++, `P3Avatar.*`, `P3Character.*`)**
- `AP3Avatar` : corps et tête générés par Mutable (même montage que l'acteur de la carte Showcase), menu construit
  **automatiquement** à partir des paramètres de l'objet + 3 lignes « Visage % Vivian / Kelvin / Lorenzo » (pas de
  10 %). **Chronomètre** de chaque changement (de la demande à la fin de la génération) + pic de mémoire, affichés à
  l'écran et écrits dans `Saved/P3/generation_times.csv`.
- `AP3Character` : **Tab** bascule personnalisation ↔ **première personne** (logique de P2 : tête et poils invisibles
  pour soi avec ombre, copie « cou seul », caméra entre les yeux). `AP3HUD` : menu dessiné en C++.
- **Autotest** `-P3SelfTest -P3SelfTestQuit` : parcourt chaque option, mélange les visages, aléatoire, sauvegarde /
  rechargement, bascule, captures (`Saved/P3/selftest_*.png`, rapport `selftest.txt`).

**Résultats (jeu lancé depuis l'éditeur, `-game`)**
| Changement | Temps de génération | Pic mémoire |
|---|---|---|
| Visage (morphose temps réel) | **< 12 ms, sans régénération** | 0 |
| Coiffure tresses → afro (1re fois) | 397 ms | — |
| Autres options (haut, chaussures, bas, coiffure) | **34 à 74 ms** | +4 à +67 Mo |
| Aléatoire / valeurs par défaut / rechargement | 36 à 763 ms (le plus long au premier passage) | +4 à +105 Mo |
- ✅ Le mélange de visages marche **sur le visage généré par Mutable** (capture 100 % Kelvin nettement différente).
- ✅ **P4** : configuration écrite en texte (JSON : objet Mutable, poids des visages, valeur de chaque option),
  **rechargée à l'identique** (texte relu = texte sauvegardé), F5 / F9 dans le jeu.
- ✅ Première personne avec l'avatar Mutable : caméra sur la tête, corps visible, cou bouché, ombre avec cheveux.
- ⚠️ La **1re génération échoue** à chaque lancement (`EUpdateResult::Error`) puis réussit 1 s plus tard (relance
  automatique) ; cause non élucidée (objet en cours de chargement ?).
- ⚠️ **Trou dans le sweat** sur la poitrine dans certaines combinaisons : découpage des vêtements de l'exemple d'Epic
  (non lié au visage), non corrigé.
- ⚠️ Peau et textures restent celles d'Ada quel que soit le mélange (déjà noté en P1).

**P3c — première version empaquetée (2026-11-30, ~10 min d'empaquetage)** : `E:\Dev\Proto\AvatarEvalBuild\Windows\`
(Windows, Development, **1,81 Go**), carte de départ `/Game/P3/P3_Main`. Réglages ajoutés au prototype :
`GameDefaultMap` = P3_Main, liste de cuisson limitée à P3_Main + dossier de l'objet Mutable (copies d'origine des `.ini`
gardées dans `%TEMP%`). **Autotest dans la version empaquetée réussi** : menu 7 lignes, P4 identique au
rechargement, bascule Tab, première personne avec cou ; plus d'échec de la 1re génération.

| Version empaquetée | Temps | Pic mémoire |
|---|---|---|
| 1re génération (chargement compris) | **7,0 s** | +921 Mo |
| Chaque option ensuite | **68 à 110 ms** | +7 à +54 Mo |
| Visage (morphose) | instantané (sans régénération) | 0 |

**P6 — `UAnimInstance` C++ (sans graphe) + post-traitement d'Epic** (`P6AnimInstances.*`) : `UP6BodyAnimInstance`
(pose calculée en C++ dans le « proxy » : bras baissés depuis la pose A, cou et tête qui suivent le regard en première
personne) ; `UP6FaceAnimInstance` (recopie la pose du corps sur les os communs, comme « Copy Pose From Mesh ») ;
**l'Animation Blueprint de post-traitement d'Epic `ABP_Face_PostProcess` (RigLogic) tourne toujours sur le visage**
(vérifié par l'autotest, version empaquetée). Va dans le sens de la règle R1 du § 8.2 (à trancher par le porteur).
Erreur corrigée en route : la tête basculait en arrière quand on regardait vers le bas (signe inversé).

**P5 — IK avec cibles simulées** (même fichier) : IK à deux os (`AnimationCore::SolveTwoBoneIK`) des deux bras vers
deux cibles simulées devant la poitrine (stand-in des manettes VR), qui tournent lentement ; touche **I**. Vu à la
première personne : les deux mains devant soi. **Test au casque : à faire avec le porteur** (non fait).

**Version empaquetée n° 2 (P3 + P4 + P5 + P6)** : `E:\Dev\Proto\AvatarEvalBuild\Windows\MutableSample.exe`,
~10 min d'empaquetage, autotest réussi (1re génération 0,6 s, options 54–66 ms).

**Phase M — mise en place (même session autonome)**
- **Scène et parcours de la 1.7 repris à l'identique** : carte `L_RenderTest` et ses assets Megascans (`Content/Fab`,
  1,4 Go) **copiés** du projet Eudoria vers le prototype (copie locale, Eudoria non modifié) ; code du parcours
  (`EudoriaRenderBenchmark`, `EudoriaBenchmarkStats`) **recopié tel quel** (seuls le nom du module et la catégorie de
  journal changent) → même JSON, mêmes marqueurs CSV, **même outil `tools/dev/measure-render.ps1`**.
- `AP7BenchGameMode` (prototype) : crée N avatars Mutable (configuration et mélange de visages **aléatoires**,
  animation C++ de P6), les place **en grille devant la caméra de mesure** (rangs à 3, 5, 7, 9, 11 m, 5 par rang, au
  sol), attend qu'ils soient tous générés, puis lance le parcours. `-P7LowLOD` force le LOD le plus bas.
- Version de mesure empaquetée à part : `E:\Dev\Proto\AvatarEvalBuildM` (celle du point de contrôle P n'est pas
  touchée).
- **Différences de conditions avec la 1.7** (à garder en tête) : le prototype garde `r.AllowStaticLighting=True`
  (Eudoria : False ; le changer imposait de recompiler tous les shaders, > 1 h) ; pas de personnage joueur
  (mannequin) dans la scène ; **S1 = 1 avatar vu de l'extérieur** (pas la vue à la première personne, la caméra de
  mesure remplace la vue du joueur).
- Scénarios : S0 = 0 avatar, S1 = 1, S2 = 5, S3 = 10, S4 = 20, S5 = 10 en LOD le plus bas ; qualité **Haute**,
  **2 passages**, plein écran 1920 × 1080 ; mesures faites **en l'absence du porteur**.

**Phase M — résultats** : `docs/perf/2026-11-30-2.1-avatars-16go.md` (chiffres seulement, pas de conclusion : à
faire avec le porteur). Images/s médianes au pire en Haute : S0 132 · S1 108 · S2 (5 avatars) 59 · S3 (10) 46 ·
S4 (20) 40 · S5 (10, LOD bas) 50. Incident : le 1er lancement de S5 a fini, mais l'outil n'a pas pu lire le profil CSV
encore verrouillé par le jeu (« fichier en cours d'utilisation ») ; S5 relancé une fois, mesure complète (`S5b`).

**État en fin de session autonome (2026-11-30)** : P1 à P6 faits (P5 sans casque), version empaquetée prête pour le
point de contrôle P, phase M faite à 16 Go. Rien n'a été téléchargé, installé ni acheté ; aucune connexion à un compte.
Fichiers du prototype modifiés (hors dépôt, copies d'origine dans `%TEMP%` de la session) : visage
`SKM_MH_Female_FaceMesh` (3 morphoses), objet `CO_MH_Female` (morphoses temps réel), `Config/DefaultEngine.ini`
(carte de départ), `Config/DefaultGame.ini` (liste de cuisson), `Config/DefaultEditorPerProjectUserSettings.ini`.

### 13.11 Point de contrôle P — retours du porteur (2026-11-30)
Le porteur a testé la version empaquetée. **À corriger dans le prototype** :
1. **Mélange de visages** : les curseurs s'additionnaient sans limite (tout à 100 % = tête énorme, comme à 300 %).
   Le mélange doit **toujours totaliser 100 %** : part d'Ada = 100 % moins la somme des autres ; monter un curseur
   réduit les autres. Puis captures de **mélanges à 3 visages** pour vérifier.
2. **Coupe afro complètement cassée à l'écran** : trouver la cause (coiffure « strands » expérimentale dans Mutable,
   bug connu 5.8, visage mélangé ou défaut de l'exemple) ; mesurer **la part des cheveux strands dans le coût des
   avatars** (phase M).
3. **Cou** : le problème réapparaît quand on modifie le visage → traiter la **condition C1 de l'ADR-0009**.
4. **Première personne** : les jambes ne bougent pas. Réutiliser les **animations de marche et de course de la 1.7**
   (squelettes compatibles, reciblage si besoin) pour juger la vue de son corps en marchant. **Mains dans une pose
   naturelle** quand l'IK est désactivé (aujourd'hui collées au corps de façon étrange) ; l'IK des cibles simulées
   reste un test, sur la touche I, **désactivé par défaut** (c'est déjà le cas).

**Pour plus tard (noté, non traité)** : 5. commandes peu claires et interface peu belle → chantier transverse
« Identité visuelle et ergonomie » de la ROADMAP.

**Ordre de travail proposé** : 1 (mélange à 100 %) → 3 (cou, lié à la morphose du visage) → 2 (diagnostic de la coupe
afro + coût des strands, nouvelle mesure) → 4 (marche et course, le plus long : reciblage d'animations).

**Point 1 — fait (2026-11-30)** : le mélange totalise **toujours 100 %**. Le menu a une 4e ligne « Visage % Ada
(base) » ; monter un curseur réduit les autres en proportion (s'ils étaient tous à 0, le reste va à Ada ; baisser Ada
seule répartit le reste à parts égales) ; aléatoire et rechargement normalisés aussi (un fichier ancien qui dépasse
100 % est ramené à 100 %). Touche **F** : gros plan sur le visage. Autotest `-P3FaceShots` : 4 visages purs, 5
mélanges à 3 visages, puis **tous les curseurs poussés au maximum → total 1,000** (le dernier poussé l'emporte).
Planche : `E:\Dev\Proto\AvatarEval\Saved\P3\P3_melanges_3_visages.jpg` — têtes de taille normale, traits
intermédiaires cohérents. (Testé en jeu lancé depuis l'éditeur ; nouvelle version empaquetée à la fin des corrections.)

**Correction d'un diagnostic de la session autonome** : le « trou dans le sweat » n'est **pas** un défaut de l'exemple
d'Epic. Il n'apparaît qu'avec Kelvin et Lorenzo (cou plus large) : c'est la **peau du cou morphosé qui traverse le
haut** → relève du point 3 (condition C1).

**Point 3 — cou (condition C1) — fait (2026-11-30)** : les 3 morphoses d'identité sont **recalculées sans le cou**
(`Scripts/p3_morphs_v2.py`) : pour chaque sommet, la morphose est multipliée par (1 − poids de peau sur les os du cou,
du dos et des clavicules : `neck_01/02`, `spine_*`, `clavicle_*`…), et le visage cible est **recalé sur les sommets
purement « cou »** (148 au LOD0) au lieu du centre du visage. Résultat : sommets du cou immobiles, transition douce
vers la tête (déplacement max. 4 à 16 mm dans la zone de transition), sur les 4 LOD. **Plus de trou dans le sweat**
(Kelvin et Lorenzo à 100 % compris), visages toujours distincts ; première personne : cou bouché, ombre complète.
Limite : le cou reste celui d'Ada pour tous les mélanges (forme du cou non personnalisée).

**Point 2 — coupe afro — cause trouvée, contournée (2026-11-30)**
| Essai (jeu lancé depuis l'éditeur, autotest `-P3HairShots`) | Afro |
|---|---|
| Normal (Ada 100 %, sans mélange) | ❌ mèches projetées en lignes droites loin de la tête |
| Simulation physique des cheveux coupée (`r.HairStrands.Simulation 0`) | ✅ correcte |
| Simulation réinitialisée après chaque génération Mutable | ❌ |
| Sans l'animation C++ de P6 (`-P6Off`) | ❌ (mèches qui tombent à la verticale) |
| Simulation coupée composant par composant (`SetEnableSimulation(false)`) | ❌ (un composant Niagara de cheveux, créé par Mutable, continue) |
| `r.HairStrands.Simulation=0` dans `Config/DefaultEngine.ini` du prototype | ✅ correcte, Ada **et** Kelvin 100 % |
- **Cause** : la **simulation physique de la coiffure afro générée par Mutable** (passerelle cheveux-Mutable
  `HairStrandsMutable`, expérimentale) : les racines des mèches ne restent pas attachées au crâne. **Ni le visage
  mélangé, ni P6** n'y sont pour quelque chose ; les tresses (courtes) n'ont pas de simulation, donc pas de défaut.
- Bug connu de la 5.8 : **non vérifié** (aucune recherche sur internet pendant cette session). Essai sur l'acteur
  MetaHuman d'origine de la carte Showcase d'Epic : **non concluant** (il s'affiche sans coiffure, tête penchée).
- **Contournement dans le prototype** : physique des cheveux coupée (les cheveux ne bougent pas avec le vent ni les
  mouvements). À reprendre plus tard (nouvelle version du moteur, ou cheveux « cards » simulés autrement) →
  **à ajouter comme condition dans l'ADR-0009** (décision du porteur).
- **Conséquence** : la **phase M du 2026-11-30 est faussée** (environ la moitié des avatars avaient une afro qui
  explosait) → à **refaire** avec la version empaquetée finale, plus une mesure sans cheveux « strands »
  (`r.HairStrands.Strands 0`) pour isoler leur coût.

### 13.12 Session autonome n° 2 (2026-11-30, porteur absent ~4 h)
**RAM** : 4,90 Go libres avant, 4,66 Go après (`wsl --shutdown`, `dotnet build-server shutdown`, Chrome fermé) ;
**Roblox refuse la fermeture normale** (laissé ouvert) ; antivirus Avast (`aswidsagent`, 2,5 Go), Spotify et Riot non
touchés (hors liste).

**Point 4 — marche, course, mains — fait** : les animations de la 1.7 (mannequin UE5 : repos, marche et course dans
les 4 directions) sont jouées sur le squelette MetaHuman du corps **sans reciblage**, en déclarant le squelette du
mannequin « compatible » avec `metahuman_base_skel` (prototype). La classe C++ du corps (P6) mélange repos → marche →
course selon la vitesse (marche 180 cm/s, course 450 cm/s avec **Maj**), choisit la direction selon la vitesse
(avant / arrière / gauche / droite), joue les animations **sur place** (os racine bloqué : elles contiennent du
« root motion »). La rotation artificielle des bras est supprimée : **la pose de repos donne des mains naturelles**.
Tête qui suit le regard et IK (touche I, désactivé par défaut) inchangés. Captures (autotest) : marche et course vues
de l'extérieur, repos mains détendues, première personne en marchant (jambe, main, ombre qui marche).
« mode toggled twice … NO » : **défaut de l'autotest** (il forçait le mode sans passer par la bascule), pas du jeu ;
autotest corrigé → « back to customization after the run: yes ».
Limites : pas de transition entre directions (changement net), pieds qui peuvent glisser légèrement (vitesses de
référence estimées), pas de saut.

**Version empaquetée n° 3 (points 1 à 4)** : `E:\Dev\Proto\AvatarEvalBuild\Windows\MutableSample.exe` (≈ 10 min),
autotests `-P3SelfTest` et `-P3FaceShots` passés **sauf P4 : rechargement non identique** (parts du visage
différentes au 8e chiffre : ma normalisation à 100 % redivisait les valeurs au chargement). **Corrigé** (pas de
division quand le total vaut déjà 100 % ; rescalage seulement pour un fichier ancien > 100 %) et vérifié en jeu
depuis l'éditeur (« P4 reload identical: yes ») → **une version empaquetée n° 4 est nécessaire** (faite après la
priorité 2 pour inclure ses tests).

**Priorité 2 — conditions ouvertes de l'ADR-0009** (jeu lancé depuis l'éditeur, planches dans
`E:\Dev\Proto\AvatarEval\Saved\P3\` et `…\Saved\P2bLongHair\planches\`)
- **C4 — mélange sur les LOD** (`-P3LODShots`, LOD de la tête forcé) : le visage Mutable a 4 LOD (= LOD 1, 3, 5, 7 de
  Creator). Kelvin 100 % et un mélange à 3 visages **gardent leur forme aux LOD 0, 1 et 2**. Au **LOD 3** (le plus
  bas, 211 sommets, vu seulement de loin), le visage **redevient celui d'Ada** alors que la morphose y est bien écrite
  dans le maillage : Mutable ne semble pas l'appliquer à ce LOD (cause non établie). Planche `P2a_lod.jpg`. Pistes :
  vérifier le nombre de LOD générés par Mutable et l'option de LOD des morphoses temps réel ; à défaut, interdire le
  LOD 3 du visage (coût à mesurer). **⚠️ ouvert.**
- **C2 — cheveux longs sur visage mélangé** : l'objet Mutable de l'exemple n'a pas de coiffure longue (tresses, afro).
  Afro sur visage mélangé : ✅ (point 2). Vrais cheveux longs : coiffure de **Lorenzo** (Creator) sur un mélange
  Lorenzo → Kelvin (méthode de P1, 40 captures) : ✅ **les cheveux longs, la moustache et le bouc suivent le visage**
  à 0 / 40 / 60 / 100 %, de face et de profil, sans flotter. Le col déchiré visible sur ces captures vient de
  l'ancienne méthode de P1 (morphose du cou), pas de celle du jeu (point 3). Limite : **physique des cheveux coupée**
  (point 2) → cheveux longs **en mouvement** non testés.
- **C3 — expressions en mouvement** (`-P3ExprShots`) : la boucle d'expression « Happy » d'Epic (10,6 s, 135 courbes)
  est jouée par la classe C++ du visage (P6) ; ses courbes pilotent le post-traitement RigLogic d'Epic (squelette du
  visage déclaré compatible avec celui de l'animation). Images successives sur un **mélange à 3 visages** et sur
  **Kelvin 100 %** : sourire, yeux et tête bougent, **sans défaut visible**. Planche `P2c_expressions.jpg`. ✅

**Version empaquetée n° 4 (2026-11-30, ~9 min)** : points 1 à 4 + correctif P4 + tests de la priorité 2 + leviers de
la priorité 3. `E:\Dev\Proto\AvatarEvalBuild\Windows\MutableSample.exe`. **Autotests réussis** : `-P3SelfTest`
(P4 identique, bascule, marche / course, retour au menu) et `-P3FaceShots` (total 1,000). Procédure de retest :
`docs/PROGRESS.md`, « Point de contrôle P ».

## 14. Proposition de découpage du reste de l'étape 2 (2026-11-30 ; **validé dans son principe par le porteur le 2026-12-03** ; ordre 2.5 / 2.6 décidé plus tard)

Hypothèse : l'ADR-0009 est accepté (MetaHuman + Mutable, mélange de visages sur une bibliothèque, compromis E en
repli) et la règle R1 (ADR-0010) aussi. Chaque sous-étape suit les règles habituelles (plan validé avant code,
tests, ADR si une techno change).

| Sous-étape | Contenu | Livrable vérifiable | Dépend de |
|---|---|---|---|
| **2.2 — Format de l'avatar et noyau** | Contrat OpenAPI (avant le code) : description de l'avatar en texte (version du format, identifiant et version de l'objet Mutable, parts du mélange de visages, options par nom) ; stockage PostgreSQL rattaché au compte ; **validation côté serveur** (options connues, parts ≥ 0 et total = 100 %, taille max.) ; lecture / écriture par le client authentifié | Tests du noyau ; un avatar enregistré puis relu à l'identique (comme P4, mais via le noyau) | ADR-0009 |
| **2.3 — Contenu avatar dans Eudoria** | Choix de l'emplacement du contenu MetaHuman / Mutable (LFS ou hors dépôt avec recette, comme les Megascans de la 1.7) ; objet Mutable « Eudoria » (bibliothèque de visages de départ, tenues, coiffures, peau) construit par **scripts Python** ; morphoses d'identité recalculées sans le cou ; extension de `NoBlueprintLogic` (R1, liste blanche) | Scripts rejouables ; test R1 vert ; taille LFS mesurée | 2.2 (format), ADR-0010 |
| **2.4 — Avatar dans le client (C++)** | Acteur avatar (Mutable), classes d'animation C++ (repos / marche / course, regard, visage avec post-traitement d'Epic), chargement de l'avatar du compte au démarrage | Version empaquetée : je me connecte, mon avatar s'affiche | 2.2, 2.3 |
| **2.5 — Éditeur d'avatar** | Écran de personnalisation (Widget Blueprints pour la mise en page seulement, ADR-0003), aperçu, mélange de visages à 100 %, sauvegarde par le noyau ; **dépend du chantier « Identité visuelle et ergonomie »** (retour 5 du point de contrôle P) | Validation de l'étape 2 : je personnalise, je me reconnecte depuis un autre poste, je retrouve exactement le même avatar | 2.4, identité visuelle |
| **2.6 — Première personne et corps** | Vue à la première personne de l'ADR-0008 dans Eudoria (tête masquée, ombre, cou animé), marche / course ; **test au casque** (IK simulé puis réel) | Captures + essai du porteur au Quest 3 | 2.4 |
| **2.7 — Performances et LOD** | Leviers retenus de la phase M (selon les mesures de la session du 2026-11-30), réglages par plateforme (PC, VR, mobile), mesure de validation du critère E3 | Rapport `docs/perf/` ; E3 atteint ou décision du porteur | 2.4 |

**Points à trancher par le porteur avant 2.2** : acceptation de l'ADR-0009 et de l'ADR-0010 ; physique des cheveux
(coupée dans le prototype, condition à ajouter) ; défaut du LOD le plus bas du visage (C4) ; où vivent les assets
MetaHuman (LFS ou hors dépôt) ; ordre 2.5 / 2.6.

**Priorité 3 — performances (en cours)** : même parcours que la 1.7, qualité Haute, **1 passage** par mesure
(version empaquetée n° 4, physique des cheveux coupée). Premiers chiffres (images/s médianes, min. des segments) :
S0 (0 avatar) 126 ; **S3 (10 avatars) 70** (1 % les plus lentes 52 ; Game 7,2 / Render 13,7 / GPU 9,5 ms) ;
S3 sans aucun poil 92. **La limite est le fil de rendu du processeur**, pas le GPU. La phase M du matin (46 i/s)
était faussée par l'afro qui explosait. Leviers et décomposition par différence (peau, ombres, Lumen) : en cours.
Perte visuelle des leviers « cartes » et « biais de LOD » : `Saved\P3\P3_leviers_visuel.jpg` (cartes : très visible
de près, invisible de loin ; biais de LOD 1–2 : minime).

### 13.14 Session autonome n° 4 (2026-12-03) — vue vers le bas en VR
Défaut reproduit avec un casque simulé (`-P8DownShots -P8FakeVR -P8OldVR`), puis corrigé ; cause et solution dans
l'ADR-0008. Mesure « caméra devant la base du cou » à 0 / -30 / -60 / -85° : **avant** 6,2 / 5,6 / 5,8 / 6,2 cm ;
**après** 13,2 / 16,6 / 16,5 / 16,8 cm (PC : 13,9 / 16,8 / 17,1 / 16,8 cm), version empaquetée n° 6. La vue PC n'est pas
dégradée (mêmes captures, plan de coupe à 3 cm), autotest complet réussi. **Pas testé au casque.** Limite mesurée : si la
tête tournait sur place, sans bouger (cas irréaliste), le corps remonterait de 16 cm à -85°.

### 13.13 Session autonome n° 3 (2026-11-30, soir, ~3 h)
**Résumé de la session** : mode VR prêt (non testé au casque) ; **physique des cheveux réglée** (cause : solveur
« Cosserat Rods » de l'afro de l'exemple) ; mesures « place publique » (25–30 avatars de 3 à 40 m : 53–56 i/s) et coût
de la simulation des cheveux (10 avatars : 62 contre 72 i/s) — une première série faussée par un jeu resté ouvert a
été écartée et refaite ; mesures de durée de la 1.4 refaites au repos ; plan de la 2.2 proposé ; bilan de la 2.1 en
tête de `PROGRESS.md`.
Aucune extinction n'était programmée (`shutdown -a` : « rien à annuler »).

**Tâche 2 — mode VR (OpenXR) dans le prototype** (code C++, non testé au casque) : plugin **OpenXR activé dans le
prototype seulement** ; runtime OpenXR actif sur le PC = **Meta Horizon Link** (registre `ActiveRuntime`). Le mode VR
s'active **automatiquement si un casque est détecté** au lancement : première personne, caméra pilotée par le casque
(origine au sol), corps MetaHuman placé sous le casque (même cap, yeux de l'avatar à la hauteur du casque — les pieds
peuvent donc flotter ou s'enfoncer si ta taille diffère de celle de l'avatar), **tête et cou orientés par le casque**,
**IK à deux os des deux bras vers les manettes** (P5 réutilisé), tête masquée pour soi, ombre conservée. Commandes :
stick gauche = marcher (dans la direction du regard), **stick droit = rotation par crans de 45°** (aussi flèches
gauche / droite), **B = recentrer** (aussi touche C), Y = personnalisation, X = IK des cibles simulées. Vérifié **sans
casque** par un casque simulé (`-P8FakeVR -P8VRShots`) : corps posé sous la tête, tête qui suit l'inclinaison, mains
qui suivent leurs cibles (journal de diagnostic : cibles devant le corps, à 30–45 cm des épaules). Limite : rotation
des mains non reprise des manettes (position seulement).

**Tâche 3 — physique des cheveux : vraie solution trouvée**
| Essai (simulation active) | Afro |
|---|---|
| Afro générée par Mutable | ❌ explose |
| Afro d'Epic posée directement sur la tête générée (sans Mutable pour les cheveux) | ❌ explose |
| **Test pur** : visage d'origine de l'exemple + afro d'Epic + liaison exacte, sans Mutable ni code d'avatar | ❌ **explose** → **Mutable n'est pas en cause** |
| Lecture des réglages : afro = solveur **« Cosserat Rods »** ; coiffure longue de Lorenzo (Creator, simulée sans souci en P2) : autre solveur | — |
| **Afro passée au solveur standard « Angular Springs »** (asset du prototype, copie d'origine `Saved/Hair_L_AfroCurly.uasset.orig`), objet Mutable recompilé | ✅ **stable**, Ada et Kelvin 100 %, **à l'arrêt, en marchant et en courant** |
- **Cause** : le solveur de simulation **Cosserat Rods** de l'afro de l'exemple (5.8). Bug connu ou réglage propre à
  cet asset : non vérifié (pas d'accès internet utilisé).
- **Contournement global retiré** : `r.HairStrands.Simulation=0` supprimé de la configuration du prototype ; les
  cheveux sont de nouveau simulés. Coût de la simulation : mesuré ci-dessous (tâche 4).

**Tâche 4 — performances, scénario « place publique »** : `docs/perf/2026-11-30-2.1-leviers-16go.md`, section
« Session autonome n° 3 ». 25 à 30 avatars de 3 à 40 m, cheveux simulés : **54 i/s** (25, sans levier),
**56** (25, cartes au-delà de 8 m + biais de LOD 1 + URO), **53** (30, mêmes leviers) ; 10 avatars : **62** avec
simulation des cheveux, **72** sans. La limite reste le fil de rendu du processeur. ⚠️ Une première série a été
**écartée** : un jeu laissé ouvert par l'essai `-vr` (lanceur fermé, jeu non) tournait en arrière-plan ; tout a été
refait. Une mesure (Q03) n'a pas de profil CSV (fichier verrouillé deux fois) : chiffres lus dans le JSON du jeu.

**Tâche 5 — mesures de durée de la 1.4** : refaites au repos (Docker, base et noyau lancés puis arrêtés, WSL arrêté) ;
résultats dans `docs/plans/etape-01-4.md`, fin du § 15. Écarts sans direction constante, mais > 1 ms dans 3 séries
sur 6 → à juger par le porteur.

**Tâche 6 — documents** : plan de la sous-étape 2.2 proposé (`docs/plans/etape-02-2.md`, statut Proposé, en
attente des décisions sur les ADR-0009 et ADR-0010) ; bilan de la 2.1 en tête de `docs/PROGRESS.md`.
