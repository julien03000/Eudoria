# Plan — Sous-étape 2.2 : format de l'avatar et noyau

- **Statut :** ✅ **réalisée le 2026-12-04, validée par le porteur le 2026-12-04** (plan validé le 2026-12-03, avec les
  recommandations Q1 à Q6 ; bilan au § 10).
- **Branche :** `etape-02-avatars` (sous-étape de l'étape 2).
- **Liée à :** ADR-0001 (noyau, contrats OpenAPI écrits avant le code), ADR-0002 (PostgreSQL, migrations), ADR-0009 ;
  plan 2.1 § 14 (découpage proposé) ; prototype P4 (configuration en texte rechargée à l'identique).

## 1. Objectif

Le noyau **stocke et rend** la description de l'avatar de chaque compte, et **refuse** toute description invalide
(le serveur fait autorité). À la fin de la 2.2, sans aucun client graphique : un avatar écrit par un compte est relu
**à l'identique** par ce compte, depuis n'importe quel poste ; un avatar invalide est refusé avec une erreur claire.

**Hors de la 2.2** (sous-étapes suivantes proposées) : contenu MetaHuman / Mutable dans Eudoria (2.3), avatar dans le
client (2.4), éditeur d'avatar (2.5), première personne (2.6), performances (2.7).

## 2. Ce que le prototype a établi (2.1)

- Une configuration d'avatar tient dans un **petit texte** : identifiant de l'objet Mutable, parts du mélange de
  visages, valeur de chaque option **par son nom** (P4, rechargé à l'identique).
- Les parts du visage doivent **totaliser 100 %** (retour du point de contrôle P).
- Les options et leurs valeurs possibles dépendent de l'objet Mutable : le noyau doit connaître ce **catalogue** pour
  valider (sinon un client modifié pourrait enregistrer n'importe quoi).

## 3. Questions tranchées (porteur, 2026-12-03 : toutes les propositions sont retenues)

| # | Question | Ma proposition |
|---|---|---|
| Q1 | Le noyau valide-t-il les options contre un **catalogue** (liste des options et valeurs permises), ou seulement la forme du texte ? | **Catalogue** : le serveur fait autorité (vision, CLAUDE.md) |
| Q2 | Où vit le catalogue ? | Fichier de données versionné dans le dépôt (`core/…/AvatarCatalog/<version>.json`), **produit par un script** à partir de l'objet Mutable (2.3) ; le noyau le charge au démarrage |
| Q3 | Un avatar par compte, ou plusieurs (tenues enregistrées) ? | **Un seul** pour l'étape 2 (livrable de la ROADMAP) ; plusieurs = plus tard |
| Q4 | Historique des versions de l'avatar ? | Non (dernière version seulement) + date de mise à jour |
| Q5 | Qui peut **lire** l'avatar d'un autre joueur ? | Lecture publique par pseudo **réservée aux mondes** (ticket d'entrée, ADR-0007) — à préciser à l'étape 3 ; pour la 2.2, seulement « mon avatar » |
| Q6 | Avatar par défaut d'un compte neuf | Le noyau renvoie un avatar par défaut défini par le catalogue (pas d'écriture en base tant que le joueur n'a rien changé) |

## 4. Le format (proposition, contrat avant le code)

Texte JSON, **petit et stable** :
```json
{
  "formatVersion": 1,
  "catalog": "eudoria-avatar-1",
  "face": { "base": "ada", "mix": { "vivian": 0.3, "kelvin": 0.3 } },
  "options": { "hair": "afro", "shirt": "on", "shoes": "on", "trousers": "on" }
}
```
- `face.base` + `face.mix` : parts des visages de la bibliothèque ; la part de la base = 1 − somme ; **somme ≤ 1**,
  chaque part ∈ [0, 1], au plus N visages dans le mélange (N à fixer, ex. 3).
- Identifiants **stables et en minuscules** (indépendants des noms internes des assets).
- Nombres : **précision fixée** (ex. 3 décimales) et arrondi côté serveur, pour éviter les écarts de virgule flottante
  vus en P4 (8e chiffre).
- Taille max. (ex. 4 Kio) ; champs inconnus refusés.

## 5. API (contrat OpenAPI `core-v1`, version mineure suivante)

| Route | Rôle |
|---|---|
| `GET /me/avatar` | mon avatar (ou l'avatar par défaut) + `updatedAt` + `catalog` |
| `PUT /me/avatar` | remplace mon avatar ; **400** avec `{field, code}` si invalide (option inconnue, valeur hors catalogue, total > 100 %…) ; **409** si catalogue obsolète ; protégé par jeton d'accès (`eudoria-access+jwt`) |
| `GET /avatar-catalogs/{id}` | le catalogue (options, valeurs, visages) pour que le client construise son éditeur |

Erreurs au format existant du contrat (`{"field", "code"}`) ; limitation de débit comme les autres routes `/me`.

## 6. Noyau

- **Nouveau module `Eudoria.Core.Avatars`** (monolithe modulaire, ADR-0001) : son **schéma PostgreSQL** et ses
  **migrations** ; ne lit jamais les tables d'Identité (il reçoit l'identifiant du compte depuis le jeton vérifié).
- Table `avatars.avatar` : `account_id` (clé), `format_version`, `catalog`, `document` (jsonb), `updated_at`.
- Validation en C# contre le catalogue chargé ; **canonicalisation** (ordre des clés, arrondi) avant stockage, pour
  que « relu à l'identique » soit garanti octet pour octet.

## 7. Tests (définition de « terminé »)

- Unitaires : validation (chaque règle : option inconnue, valeur inconnue, part négative, total > 1, trop de visages,
  taille, champ inconnu), canonicalisation, avatar par défaut.
- Intégration (base réelle, comme la 1.x) : écrire puis relire **à l'identique** ; un autre compte ne voit pas mon
  avatar ; jeton absent / expiré → 401 ; débit → 429.
- Contrat : les réponses respectent `core-v1.yaml`.
- Mesure : taille moyenne d'un avatar stocké, temps de `PUT` / `GET`.

## 8. Risques

| Risque | Parade |
|---|---|
| Catalogue désynchronisé de l'objet Mutable | Catalogue généré par script depuis l'objet Mutable (2.3), avec un test qui compare |
| Écarts de virgule flottante (vus en P4) | Arrondi et canonicalisation côté serveur |
| Évolution du format | `formatVersion` + `catalog` ; migration des documents par le noyau quand le catalogue change |
| Avatars visibles par les autres (étape 3) | Hors 2.2 ; à décider avec les tickets d'entrée des mondes |

## 9. Commits prévus (petits)
1. `docs(api): add avatar routes to core public v1 contract`
2. `feat(avatars): add avatar module, schema and migration`
3. `feat(avatars): validate and canonicalize avatar documents against a catalog`
4. `feat(avatars): add GET/PUT /me/avatar and catalog route`
5. `test(avatars): add unit, integration and contract tests`
6. `docs(architecture): describe the avatar module` (+ `PROGRESS.md`)

« OK » du porteur reçu le 2026-12-03.

## 10. Bilan : écarts et résultats (2026-12-04)

### Ce qui marche, vérifié
| Vérification | Résultat |
|---|---|
| Tests du noyau | **471 sur 471** réussis, **0 avertissement**, format du code vérifié |
| Tests de mutation (on abîme le code exprès) | **37 sur 37** détectés ; le code intact passe les mêmes tests |
| Migration de la base locale | appliquée (schéma `avatars`) |
| Lancement réel (noyau + base, HTTPS) | avatar par défaut, enregistrement, relecture **identique octet pour octet** depuis une autre session |
| Refus réels | total > 100 %, option inconnue, catalogue inconnu, texte illisible, texte trop gros → **400** ; l'avatar enregistré reste intact |
| Sans jeton / catalogue inexistant / trop d'envois | **401** / **404** / **429** |
| Taille d'un avatar stocké | **276 octets** (352 avec la ligne complète) ; réponse : 289 octets ; catalogue : 507 octets |
| Temps sur ce poste | `PUT` : médiane **10,3 ms**, max 15,0 ms (25 envois) ; `GET` : médiane **9,0 ms**, max 14,9 ms (50 lectures) |

Ces temps sont mesurés en local, un appel à la fois, avec **un seul** avatar en base : ils ne disent rien de la tenue en charge.

Sur les 36 mutations d'origine, 31 étaient détectées. Deux passaient inaperçues (n° 7 et n° 29) : **deux tests ajoutés**.
Trois ne compilaient pas (n° 12, 16, 24) : réécrites, puis détectées. Une 37e a été ajoutée, pour le test qui vérifie que la
base suit le code.

### Écarts et précisions par rapport au plan
1. **Catalogue** : généré par `tools/avatars/build-avatar-catalog.ps1` depuis un fichier source tenu à la main, **pas encore
   depuis l'objet Mutable** (la liste des options n'était pas lisible en chargeant l'objet sans l'éditeur). Reporté à la 2.3.
2. `GET /me/avatar` : `updatedAt` absent tant que rien n'est enregistré ; le catalogue en vigueur s'appelle `currentCatalog`.
3. `GET /avatar-catalogs/{id}` demande un jeton d'accès ; catalogue inexistant → 404.
4. `PUT` : catalogue inconnu → 400 ; catalogue dépassé → 409. Toutes les options du catalogue sont obligatoires, et toutes
   les règles non respectées sont listées d'un coup.
5. **Arrondi** : tolérance de 0,0005 sur le total ; l'excédent dû à l'arrondi est retiré à la plus grande part ; les parts
   nulles sont retirées.
6. **`jsonb`** ne garde pas l'ordre des clés : l'identité octet pour octet vient de la réécriture canonique à la lecture.
7. Pas de lien (clé étrangère) vers la table des comptes : le module ne dépend pas des tables d'Identité.
8. **Code partagé avec Identité** : `ClientAddress.cs` est compilé dans les deux modules, et deux petits types d'erreur sont
   recopiés. Un projet commun serait plus propre, mais c'est un choix d'architecture : **à décider par le porteur**.
9. Le découpage des commits diffère un peu du § 9 ; une première série (`3271531`, `18c5d65`) regroupe routes et tests.

### Reste ouvert
- Comptes de test laissés en base locale : celui de ce lancement (`real22…@example.test`) et les 202 de la mesure de la
  1.4 du 2026-11-30 ont été **supprimés le 2026-12-04** à la demande du porteur (203 comptes, 2 sessions, 1 avatar).
