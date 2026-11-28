# Recherche — Avatars dans Unreal 5.8 (phase R de la sous-étape 2.1)

> Date : **2026-11-28**. Moteur vérifié : **UE 5.8.4** installé (`E:\Epic Games\UE_5.8`).
> Plan : `docs/plans/etape-02-1.md`. Statut : **point de contrôle R** (rien n'a été installé ni téléchargé).
>
> Légende : ✅ **établi** (doc officielle d'Epic ou code du moteur installé) · 🔶 **hypothèse** à prouver dans le
> prototype · ❓ **inconnu**.

## 0. Résumé en 8 lignes

1. ✅ **Tout le nécessaire est déjà dans le moteur installé** : plugins MetaHuman (1,9 Go), Mutable, RigLogic,
   DNACalib, IK Rig, Full Body IK, OpenXR. **Aucune installation de moteur ou de plugin n'est à prévoir.**
2. ✅ Dans le jeu, le joueur peut changer : **tête (parmi des têtes fixes), corps, peau, yeux, maquillage, cheveux
   (coupe et couleur), vêtements, tatouages/logos** (Mutable, « prêt pour la production » en 5.8).
3. ✅ **Le mélange de visages façon MetaHuman Creator (60 % A + 40 % B) n'est pas possible dans le jeu par la voie
   officielle** : Epic l'écrit, et le code de ce mélange est dans des modules réservés à l'éditeur, que la licence
   interdit de distribuer dans notre client (§ 2).
4. 🔶 **Une voie non officielle existe** : précalculer chaque visage comme une « morphose » d'une tête commune, puis
   mélanger les poids dans le jeu avec Mutable (briques de production), et recalculer le rig facial (DNA) avec
   DNACalib, qui, lui, fonctionne dans le jeu. **C'est le premier essai du prototype** (§ 3).
5. **Combinaisons** (§ 4) : sans mélange, le nombre de **visages** distincts = taille de la bibliothèque (ex. 20) ;
   avec un mélange de 2 visages par pas de 10 %, **~1 700** visages pour 20 préparés. Avec le reste des options, les
   combinaisons totales se comptent en **dizaines de milliards** dans les deux cas.
6. ✅ Un MetaHuman **impose des Animation Blueprints fournies par Epic** (post-traitement du visage, du corps, des
   vêtements) → la règle de l'ADR-0003 devra les accepter sur une liste blanche (option R1 du plan) (§ 6).
7. ✅ **Licence** : compatible avec un créateur d'avatar dans le jeu ; interdits : distribuer les outils de l'éditeur,
   et utiliser les MetaHumans pour **entraîner une IA** (§ 7).
8. ✅ **VR** : **Meta Horizon Link est déjà installé** sur ce PC (1,7 Go sur C:, à jour du 22/11/2026) et déclaré
   comme moteur OpenXR actif ; le plugin OpenXR est dans le moteur. **Rien à installer** pour le test au casque (§ 8).

## 1. Ce que contient le moteur installé (code lu le 2026-11-28)

| Plugin (dossier) | Rôle | Modules **jeu** (Runtime) | Modules **éditeur seulement** | Statut déclaré |
|---|---|---|---|---|
| `MetaHuman/MetaHumanCharacter` | Création (Creator) et assemblage | `MetaHumanCharacter`, `MetaHumanCharacterPalette` (instances, collections), `MetaHumanDefaultPipeline` | `MetaHumanCharacterEditor` (sculpter, **mélanger**), `…PaletteEditor`, `…EditorPipeline` | Bêta |
| `MetaHuman/MetaHumanCoreTechLib` | Cœur technique de Creator | `MetaHumanCoreTech` (données) | **`MetaHumanCoreTechLib`** (contient `BlendPresets`, `Blend` du visage et du corps) | — |
| `MetaHuman/MetaHumanSDK` | Outils MetaHuman | `MetaHumanSDKRuntime` | `MetaHumanSDKEditor`, `InterchangeDNA` | — |
| `MetaHuman/MetaHumanCrowd` | Foules | `MetaHumanCrowd` | `MetaHumanCrowdEditor` | Expérimental |
| `Mutable` | Personnalisation à l'exécution | `MutableRuntime`, `CustomizableObject` | `CustomizableObjectEditor`, `MutableTools` | **Bêta** dans le fichier du plugin, mais **« prêt pour la production »** selon Epic (27/10/2026) |
| `Animation/RigLogic` | Animation du visage (DNA) | `RigLogicLib`, `RigLogicModule` | `RigLogicEditor` | — |
| `Animation/DNACalib` | **Modifier un DNA** (sommets, articulations, morphoses) | `DNACalibLib`, `DNACalibModule` | — | — |
| `Animation/IKRig`, `Experimental/FullBodyIK` | IK | oui | — | FullBodyIK : Expérimental |
| `Runtime/OpenXR` (+ `OpenXRHandTracking`, `OpenXREyeTracker`) | VR | oui | — | — |
| `Experimental/HairStrandsMutable` | Coiffures (« grooms ») dans Mutable | oui | — | Expérimental |

Mutable et MetaHumanCharacter sont **désactivés par défaut** : il suffit de les activer dans le `.uproject` du
prototype. Le plugin « RigLogic Extensions for Mutable » cité par la documentation 5.7 **n'existe pas** dans la 5.8
installée : en 5.8, c'est le plugin MetaHuman qui pilote Mutable (« objet personnalisable sans données »,
`GetMutableEditorPipeline`). 🔶 À confirmer sur l'exemple.

## 2. Q1 — Personnalisation par le joueur, dans le jeu

### 2.1 Ce qui est possible (✅)
| Élément | Comment | Source |
|---|---|---|
| Tête / visage | **Choix parmi des têtes fixes** préparées dans MetaHuman Creator ; plus, sur la tête : paramètres de matériaux, projections sur les textures, **déformation procédurale** ou découpe du maillage | Doc *Using Mutable and MetaHumans* (5.7) |
| Corps | Changer de corps, **curseur de forme** (mince → fort) avec **vêtements réajustés** automatiquement | Article Epic du 27/10/2026 |
| Peau | **Teinte de peau** paramétrique | Article Epic ; nœud `TextureInterpolate` de Mutable |
| Cheveux, pilosité | Changer de coupe ; **couleur** (mélanine, rougeur, rugosité) en paramètre « après assemblage » | Article Epic ; doc *MetaHuman Instances* |
| Vêtements, accessoires | Tenues, coiffures, accessoires ; ajout de nouveaux vêtements sans modifier l'objet | Article Epic |
| Tatouages, logos | Projecteurs (décalcomanies) | Article Epic |
| Yeux, maquillage | Données présentes dans les assets **du jeu** (`MetaHumanCharacterEyes.h`, `…Makeup.h` dans le module Runtime) | Code du moteur. 🔶 Exposition au joueur à vérifier sur l'exemple |

### 2.2 Ce qui n'est pas possible par la voie officielle (✅)
- **Sculpter ou mélanger des visages dans le jeu.** Epic, doc *Using Mutable and MetaHumans* : Mutable ne peut pas
  faire la création et le mélange de visages de MetaHuman, car tout est « cuit » dans les maillages ; on peut
  seulement **changer de tête fixe** et modifier ses matériaux, textures, déformations.
  (Page lue en version **5.7** ; l'adresse 5.8 de la page renvoie à l'accueil de la documentation.)
- **Preuve dans le code** : les fonctions de mélange (`FMetaHumanCharacterIdentity::BlendPresets`,
  `FMetaHumanCharacterBodyIdentity::BlendPresets`, outils `BlendToMetaHumanCharacterPreset…`) sont dans
  `MetaHumanCoreTechLib` et `MetaHumanCharacterEditor`, deux modules de type **Editor** : ils ne sont pas compilés
  dans un jeu.
- **Et la licence l'interdit** : le CLUF d'Unreal range dans les « Engine Tools » tout module des dossiers
  Developer ou Editor ; un produit qui en contient ne peut être distribué que par Fab ou par un fork GitHub
  d'Unreal. Recompiler ces modules dans notre client n'est donc **pas une option**.

### 2.3 Les instances MetaHuman (assemblage dans le jeu)
`UMetaHumanCharacterInstance` → choix des emplacements → `Assemble()` → `SetCharacterInstance()` : fonctionne
**dans une version empaquetée**, mais **Expérimental** en 5.8 (« prudence à la livraison », doc Epic). Ça couvre
les mêmes choix que Mutable (cheveux, vêtements, paramètres de matériaux), **pas le visage**. → Mutable (production)
reste la base ; les instances seront regardées dans le prototype seulement si l'exemple d'Epic s'en sert.

## 3. Mélanger des visages dans le jeu (demande du porteur, D5) — voie non officielle 🔶

### 3.1 Idée
Tous les MetaHumans partagent la même **topologie** de tête (même nombre de sommets, même ordre) et le même
squelette du visage. On peut donc préparer **dans l'éditeur** (une fois, par script Python) :
1. une **tête de base** ;
2. pour chaque visage de la bibliothèque, une **morphose** (« morph target ») « base → visage N ».

Dans le jeu :
- **Forme du visage** : nœuds `Mesh Morph` de Mutable, chacun piloté par un **paramètre réel** (0 à 1). Mutable
  applique les poids au moment de la composition. ✅ Ces nœuds existent en 5.8 (`CONodeSkeletalMeshMorph`,
  `CustomizableObjectNodeMeshMorph`).
- **Squelette du visage** : nœud `Reshape` de Mutable avec **déformation du squelette** (`bReshapePose`), pour que les
  articulations suivent la nouvelle forme. ✅ Option présente dans le code.
- **Animation du visage (RigLogic)** : le DNA (rig) doit correspondre au nouveau visage. **DNACalib est un module du
  jeu** ✅ : ses commandes `SetVertexPositions`, `SetNeutralJointTranslations`, `SetNeutralJointRotations`,
  `SetBlendShapeTargetDeltas` permettent de **calculer un DNA mélangé** (A × 0,6 + B × 0,4) en C++, puis de
  l'appliquer (`UDNAAsset::SetDNAReader`, `InitializeForRuntimeFrom`). ✅ Fonctions présentes.
- **Textures du visage** (rides, normales) : mélange par `TextureInterpolate` de Mutable ✅, ou textures de base
  communes + teinte de peau.

### 3.2 Ce qui peut échouer (à prouver en premier dans le prototype)
| Risque | Pourquoi | Essai |
|---|---|---|
| Visages intermédiaires « bizarres » | Creator mélange dans son propre espace (régions, symétrie), pas forcément en ligne droite | Captures 0 / 40 / 60 / 100 % sur 2–3 paires |
| **Expressions fausses** (sourire, clignement, bouche) | DNA mélangé incohérent (articulations, correctifs) | Animation du visage sur le visage mélangé |
| **Cheveux et sourcils qui flottent** | Les coiffures sont **liées** à un maillage de visage précis ; la doc Epic dit que le **re-liage dans le jeu n'est pas encore géré** | Coiffure sur visage mélangé ; repli : cheveux en « cartes », ou liage à la tête de base |
| Mémoire | Une morphose par visage de la bibliothèque, sur chaque LOD | Mesure avec 5, puis 20 morphoses |
| Temps de génération | Mutable + DNACalib à chaque changement de curseur | Chronométrage (cible : < 2 s, à confirmer) |
| Maintenance | Rien d'officiel ; peut casser à une version du moteur | Noté comme risque dans l'ADR |

**Si ça échoue** : bibliothèque de visages **fixes** (compromis E pur), éventuellement enrichie de **réglages locaux
procéduraux** que Mutable permet officiellement (ex. léger élargissement de la mâchoire par déformation), à
évaluer aussi.

## 4. Estimation du nombre de combinaisons

Chiffres **illustratifs** : les vrais nombres (coupes, tenues…) dépendront de ce que contient l'exemple Mutable et
de ce qu'on ajoutera ; les paramètres continus (teinte, couleur) sont comptés en **pas perceptibles**.

| Élément | Hypothèse | Nombre |
|---|---|---|
| Visages préparés | bibliothèque de départ | F = 20 |
| **Visages sans mélange** | = F | **20** |
| **Visages avec mélange de 2** (pas de 10 %, 9 intermédiaires par paire) | F + C(F,2) × 9 = 20 + 190 × 9 | **1 730** |
| Visages avec mélange de 3 (pas de 10 %) | ~ C(20,3) × 36 + … | ~ 41 000 |
| Corps | ~6 types × 10 pas du curseur | 60 |
| Teinte de peau | pas perceptibles | ~20 |
| Yeux (couleur) | | ~10 |
| Coiffures × couleur | ~15 × ~10 | 150 |
| Tenues (haut × bas × chaussures) | 10 × 10 × 5 | 500 |
| **Total sans mélange** | 20 × 60 × 20 × 10 × 150 × 500 | **~1,8 × 10¹⁰** |
| **Total avec mélange de 2** | × 1 730 / 20 | **~1,6 × 10¹²** |

**Lecture :** le total est énorme dans tous les cas ; ce qui compte pour « mon avatar est unique », c'est le nombre de
**visages reconnaissables**. Sans mélange : 20 (ou 50, 100… selon l'effort de préparation, ~1 visage = 1 session de
travail dans Creator + script). Avec mélange : la même bibliothèque donne ~**85 fois** plus de visages.

## 5. Q2 / Q3 / Q5 / Q6 — Première personne, coût, IK, LOD (ce que dit la doc)

- **Première personne** ❓ : aucune doc Epic sur « masquer la tête d'un MetaHuman pour son propriétaire ». Le visage
  est un composant séparé du corps (Mutable, Creator) → `SetOwnerNoSee` + ombre d'objet masqué (« hidden shadow »)
  sur le composant tête, cheveux, sourcils, cils. Difficultés probables : le **cou** (coupure entre tête et corps),
  les **cheveux longs** qui tombent sur les épaules. → essai P2.
- **Coût** : Epic écrit que les MetaHumans sont **très coûteux** et que Mutable sert justement à retirer LOD,
  sections et os inutiles. 5.8 : précision de RigLogic **FP16/FP32** et plage de LOD **par plateforme** ✅. Pas de
  chiffre officiel de nombre d'avatars à l'écran ❓ → mesures M.
- **Foules** (Expérimental) : avatars lointains en *Instanced Skinned Mesh*, sans Animation Blueprint de
  post-traitement, cheveux en cartes. Pas nécessaire pour la 2.1 (on vise ~10–20 avatars proches).
- **IK du corps entier** : IK Rig et Full Body IK (Expérimental) sont dans le moteur ; le squelette MetaHuman est
  compatible avec celui du mannequin d'Unreal (même hiérarchie de base) 🔶. Aucune doc lue sur l'IK « 3 points »
  (casque + 2 manettes) pour MetaHuman ❓ → essai P5 (cibles simulées puis casque).
- **Mobile / VR autonome** : LOD bas et FP16 existent ✅ ; pas d'export Quest dans la 2.1 (fin d'étape 4).

## 6. Q4 — Animation Blueprints : ce qu'impose MetaHuman (✅ contenu du moteur)

Le plugin MetaHuman du moteur fournit (assets binaires, **avec logique dans des graphes**) :

| Asset | Rôle |
|---|---|
| `Face/ABP_Face_PostProcess` | Post-traitement du visage (RigLogic, correctifs) — **obligatoire** pour un visage animé correctement (doc Mutable + MetaHuman) |
| `Body/ABP_Body_PostProcess` | Correctifs du corps |
| `Animation/ABP_Clothing_PostProcess` | Vêtements |
| `Face/ABP_Face`, `Face/CR_MetaHuman_HeadMovement_IK_Proc`, `Controls/CR_MH_Function_Library` | Visage, Control Rig de la tête |
| `Animation/ABP_AnimationPreview`, `ABP_MH_LiveLink` | Aperçu, capture (pas pour le jeu) |

Conséquence : sans exception, **aucun MetaHuman ne peut fonctionner** avec la règle actuelle. Cela confirme l'option
**R1** du plan (logique à nous en C++ dans `UAnimInstance`, graphe d'assemblage seulement ; assets d'Epic **non
modifiés** sur une liste blanche nommée ; test `NoBlueprintLogic` étendu). Le prototype vérifiera qu'un
`UAnimInstance` C++ peut piloter le corps tout en gardant ces post-traitements. À noter : un plugin
`MetaHumanCharacterUAF` (Expérimental) existe pour le nouveau système d'animation d'Epic (UAF) — pas retenu
(expérimental), mentionné dans l'ADR.

## 7. Q8 — Licence (lue le 2026-11-28 ; je ne suis pas juriste)

✅ **Établi :**
- MetaHuman est inclus dans la **licence Unreal standard** (gratuit sous 1 M$ de revenus) ; MetaHumans utilisables
  avec tout moteur (metahuman.com/license).
- Les ressources MetaHuman qu'on crée peuvent être **vendues** (Fab et autres marchés) — utile pour l'étape 10.
- **IA : interdit** d'utiliser les personnages ou courbes d'animation MetaHuman pour **créer des bases de données ou
  entraîner/tester une IA** (y compris des rendus faits pour imiter MetaHuman). Les utiliser dans un flux de travail
  qui contient de l'IA est permis. → **à retenir pour la vision** (pas d'entraînement d'IA sur nos avatars).
- **Outils de l'éditeur** (« Engine Tools », modules Editor/Developer) : un produit qui en contient ne se distribue
  que par **Fab** ou un fork GitHub d'Unreal. → notre client ne contiendra **jamais** de module d'éditeur (bloque le
  mélange officiel, § 2.2) ; **important pour l'étape 10** (outils de création communautaire).
- Le CLUF compte les revenus de **contenus créés par les joueurs** vendus pour un produit dans les revenus soumis à
  redevance — pour l'étape 9/10.

🔶 **Non officiel (forum Epic)** : un créateur de personnages MetaHuman dans le jeu est permis **à condition que le
joueur ne puisse pas exporter** les assets. Cohérent avec notre architecture (le noyau stocke des **paramètres**,
jamais de fichiers 3D).

## 8. Le test au casque (D4) — ce qu'il faut installer

Constat sur ce PC (2026-11-28) :

| Élément | Nécessaire ? | État | Taille, part sur C: |
|---|---|---|---|
| **Meta Horizon Link** (application PC) | Oui (Link câble et Air Link) | ✅ **déjà installé** : `C:\Program Files\Meta Horizon`, mis à jour le 22/11/2026 ; **moteur OpenXR actif** = celui de Meta | **1,7 Go, déjà sur C:** ; rien de plus (Meta demande 4 Go d'espace libre pour l'installation, 9 Go en cas de souci de mise à jour) |
| Plugin **OpenXR** d'Unreal | Oui | ✅ dans le moteur (`Plugins/Runtime/OpenXR`) ; à activer dans le `.uproject` du prototype | 0 |
| `OpenXRHandTracking` | Non (on utilise les manettes) | dans le moteur | 0 |
| Plugin **Meta XR** (Fab) | **Non** (OpenXR suffit pour Link) | absent | — |
| **SteamVR** | **Non** | — | — |
| Plateforme cible **Android** du moteur | **Non** (seulement pour un export autonome, fin d'étape 4) | absente | — |
| Câble USB-C (USB 3) **ou** Wi-Fi 5/6 avec PC relié en filaire (Air Link) | Oui (l'un ou l'autre) | à toi de dire | — |

**Donc : aucune installation logicielle n'est nécessaire** pour le test au casque. Questions pour toi :
- **Quel modèle** de Quest (2, 3, 3S, Pro) ? (influe sur la résolution, et le Quest 3 a un suivi du corps propre à Meta
  qu'on **n'utilisera pas** : on reste sur OpenXR standard.)
- **Câble ou Air Link** ?
- ❓ Compatibilité de la **Radeon RX 9060 XT** avec Link : non trouvée dans une liste officielle de Meta lue aujourd'hui
  (la page des configurations requises n'a pas pu être lue sans accepter des cookies) ; vérifiée en pratique au
  premier essai.

## 9. Téléchargements nécessaires pour la phase P (à ajouter par toi sur Fab)

Tailles **inconnues ici** (Fab ne les affiche qu'une fois connecté) : tu me les donnes en les ajoutant, ou je les
mesure après téléchargement, **avant** l'import.

| # | Quoi | Source | Pourquoi |
|---|---|---|---|
| T1 | **Exemple Mutable pour UE 5.8** (« Mutable Sample ») | Fab, Epic, gratuit | Base du prototype (crée le projet `E:\Dev\Proto\AvatarEval`) ; contient le MetaHuman « Ada » piloté par Mutable |
| T2 | Les **ressources MetaHuman d'Epic** que l'exemple utilise (vêtements, coiffures), **si elles ne sont pas incluses** dans T1 | Fab, Epic | À voir à l'ouverture de T1 |
| T3 | 2 à 3 **visages** supplémentaires (préréglages MetaHuman) | Créés dans MetaHuman Creator (dans l'éditeur du prototype, plugin déjà installé) ou préréglages Fab | Essais de mélange (§ 3) et de bibliothèque |

Rien d'autre : pas de plugin à installer (M1 du plan devient inutile).
🔶 MetaHuman Creator peut demander une **connexion à ton compte Epic** pour certains services (ex. rig automatique) :
ce sera à toi de te connecter (M4).

## 10. Ce que le prototype doit prouver, dans l'ordre (proposition)

1. **P1 — Mélange de visages** (§ 3) : 2 visages, 0 / 40 / 60 / 100 %, neutre + expressions + cheveux. **Go / no-go
   du mélange.**
2. **P2 — Première personne** : tête masquée pour soi, ombre, cou, cheveux longs.
3. **P3 — Personnalisation** dans une version empaquetée (chaque élément du § 2.1) + temps de génération.
4. **P4 — Sérialisation** de la configuration en texte, rechargée à l'identique (Q9).
5. **P5 — IK** : cibles simulées, puis **au casque** (Link), corps vu en baissant les yeux.
6. **P6 — `UAnimInstance` C++** + post-traitements d'Epic (Q4).
7. Puis **phase M** (mesures S0–S5).

## Sources (consultées le 2026-11-28)
- Epic, *L'exemple Mutable pour la personnalisation des personnages à l'exécution est désormais mis à jour pour l'UE 5.8 !*, 27/10/2026 — https://www.unrealengine.com/news/mutable-sample-for-runtime-character-customization-now-updated-for-ue-5-8
- Epic, *Using Mutable and MetaHumans in Unreal Engine* (doc **5.7**, « Bêta ») — https://dev.epicgames.com/documentation/unreal-engine/using-mutable-and-metahumans-in-unreal-engine?application_version=5.7
- Epic, *MetaHuman 5.8 Release Notes* — https://dev.epicgames.com/documentation/metahuman/metahuman-5-8-release-notes-in-unreal-engine
- Epic, *MetaHuman Instances in Unreal Engine* (5.8, Expérimental) — https://dev.epicgames.com/documentation/metahuman/metahuman-instances-in-unreal-engine
- Epic, *MetaHuman Crowds* (Expérimental) — https://dev.epicgames.com/documentation/metahuman/metahuman-crowds-in-unreal-engine
- Epic, *Licence MetaHuman* et sa FAQ — https://www.metahuman.com/license
- Epic, *Unreal Engine EULA* (sections « Engine Tools », redevances) — https://www.unrealengine.com/eula/unreal
- Meta, *Premiers pas avec l'application Meta Horizon Link* — https://www.meta.com/help/quest/1517439565442928/
- Meta, *Dépannage de Meta Horizon Link* (9 Go d'espace) — https://www.meta.com/help/quest/975178886590868/
- Code du moteur installé : `Engine/Plugins/MetaHuman/MetaHumanCharacter`, `MetaHuman/MetaHumanCoreTechLib`,
  `Mutable`, `Animation/RigLogic`, `Animation/DNACalib` (fichiers `.uplugin` et en-têtes publics).
- Source secondaire : forum Epic, *MetaHuman EULA: permitted use in UE title's character customization system?* —
  https://forums.unrealengine.com/t/metahuman-eula-permitted-use-in-ue-titles-character-customization-system/482221
