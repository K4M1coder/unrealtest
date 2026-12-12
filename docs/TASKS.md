<!-- Fichier généré par Scripts/agent/tasks.py depuis docs/tracking.json : ne pas modifier. -->

# Tâches

Statuts : `[ ]` à faire · `[~]` en cours · `[x]` vérifié · `[!]` bloqué

**11 / 46 tâches vérifiées.**

| Jalon | Objectif | Fait |
|---|---|---|
| M0 | Socle technique et suivi | 7 / 7 |
| M1 | Premier jouable : la planète se voit et se parcourt | 4 / 7 |
| M2 | Déplacements (Apex, escalade, plongée) | 0 / 8 |
| M3 | Véhicules, orbite et EVA | 0 / 5 |
| M4 | Richesse des environnements | 0 / 7 |
| M5 | Rendu photoréaliste | 0 / 6 |
| M6 | Performance et finition | 0 / 6 |

## M0 — Socle technique et suivi

- [x] T001 · Plugins et skills Anthropic pour Unreal et Unity (Unity désactivé ensuite à la demande)
- [x] T002 · Cadre de reprise pour les agents (AGENTS.md, journal, suivi outillé)
- [x] T003 · Module C++ : planète, personnage, véhicules, recentrage
- [x] T004 · Restaurer `SandboxCharacter_CMC` (commit b6839eb) — C1
- [x] T041 · Documents d’ingénierie : README, changelog, SemVer, domaine, specs, sécurité, performance — F1, F4, F5, F6
- [x] T042 · Tests d’automatisation de `PlanetShape` — F2
- [x] T043 · Flux Git : commit sur branche d’agent, rebase, fusion dans `master` — F3 (après T042)

## M1 — Premier jouable : la planète se voit et se parcourt

- [x] T005 · Matériaux terrain et océan — A1, A5
- [x] T006 · Liste des espèces de végétation Nanite — B3, E7
- [x] T007 · Carte `PlanetExplorer` : ciel, nuages, lumière, Lumen, mode de jeu, carte par défaut — A2, A3, A4
- [x] T009 · Vérifier en jeu relief, océan, biomes, végétation ; captures sol et orbite — A1, A4, A5, B1, B2, B3 (après T005)
- [ ] T010 · Vérifier en jeu marcher, courir, sauter, s’accroupir, traversée — C2, C6 (après T005)
- [ ] T011 · Vérifier le tour de planète (recentrage, gravité, filet de sécurité) — D6 (après T010)
- [ ] T045 · Point de départ tempéré (loin de la limite des neiges) — B2

## M2 — Déplacements (Apex, escalade, plongée)

- [ ] T012 · Animations de nage, nage sur place, escalade, glissade (squelette UEFN, Python) — C7, C8, C12
- [ ] T013 · Glissade à élan : pente, direction, slide-hop, contrôle aérien — C3, C4 (après T010, T044)
- [ ] T014 · Rebond mural — C5 (après T010, T044)
- [ ] T015 · Vérifier escalade, rétablissement et nage en surface — C7, C8 (après T012, T010)
- [ ] T016 · Nage sous-marine : plongée 3D, souffle, animation — C9 (après T012)
- [ ] T017 · Ragdoll et relevé, vérifiés en jeu — C11 (après T010)
- [ ] T018 · Passe de transitions entre tous les états — C12 (après T013, T014, T015, T016, T017)
- [ ] T044 · Découper le composant personnage (actions, HUD) avec specs et tests — C1, F1, F2 (après T010)

## M3 — Véhicules, orbite et EVA

- [ ] T019 · Voitures Chaos : textures, collisions, montée et descente, conduite — D1, D5 (après T010)
- [ ] T020 · Maillages bateau, avion et hybride (collisions simples) — D2, D3, D4
- [ ] T021 · Vérifier bateau, avion, hybride en jeu — D2, D3, D4, D5 (après T020, T010)
- [ ] T022 · Sortie d’atmosphère et retour au sol sans chargement — D7, A4 (après T021)
- [ ] T023 · EVA : apesanteur, propulsion 6 axes, combinaison, rentrée et atterrissage — C10 (après T022)

## M4 — Richesse des environnements

- [ ] T024 · Sol détaillé : cailloux, branches, troncs, souches, fleurs — B4 (après T009)
- [ ] T025 · Vent sur la végétation — B5 (après T009)
- [ ] T026 · Végétation et relief lointains (imposteurs ou HLOD maison) — B9 (après T009)
- [ ] T027 · Fonds marins peuplés — B6 (après T016)
- [ ] T028 · Points d’intérêt PCG : camp, quai, piste, ruines — B7, E7 (après T009)
- [ ] T029 · Sons par biome et effets Niagara (pollen, feuilles, embruns, poussière, propulseurs) — B8, E7 (après T009)
- [ ] T030 · Personnage MetaHuman (Kellan) — E7 (après T010)

## M5 — Rendu photoréaliste

- [ ] T031 · Référence visuelle : éclairage, exposition, étalonnage type caméra réelle — A2, A3 (après T009)
- [ ] T032 · Matériaux haute qualité : relief (displacement Nanite ou POM), mouillé, transitions — A1 (après T031)
- [ ] T033 · Eau : réflexions, réfraction, rivage — A5 (après T031)
- [ ] T034 · Rendu sous-marin — A6 (après T016)
- [ ] T035 · Chasse aux défauts : LOD, apparitions, objets flottants, scintillement — A7 (après T009)
- [ ] T046 · Neige trop brûlée et nuages granuleux — A2, A3, A4

## M6 — Performance et finition

- [ ] T008 · Aperçu éditeur : aucune tuile générée fenêtre en arrière-plan — B1 (après T007) — en jeu : 546 tuiles ; non bloquant
- [ ] T036 · HUD minimaliste vérifié (action, oxygène, propulsion) et aide des touches — E1, E6 (après T010)
- [ ] T037 · Mesures images/s et à-coups : forêt, vol, orbite ; réglages — E2, E3, E4 (après T009)
- [ ] T038 · Retirer les autres systèmes de déplacement après contrôle des références — C1 (après T010)
- [ ] T039 · Essai d’endurance de 15 minutes sans erreur — E5 (après T037)
- [ ] T040 · Documentation finale et bilan des critères — E5 (après T039)
