<!-- Fichier généré par Scripts/agent/tasks.py depuis docs/tracking.json : ne pas modifier. -->

# Tâches

Statuts : `[ ]` à faire · `[~]` en cours · `[x]` vérifié · `[!]` bloqué

**45 / 118 tâches vérifiées.**

| Jalon | Objectif | Fait |
|---|---|---|
| M0 | Socle technique et suivi | 10 / 14 |
| M1 | Premier jouable : la planète se voit et se parcourt | 6 / 8 |
| M2 | Déplacements (Apex, escalade, plongée) | 0 / 8 |
| M3 | Véhicules, orbite et EVA | 1 / 8 |
| M4 | Richesse des environnements | 4 / 18 |
| M5 | Rendu photoréaliste | 1 / 12 |
| M6 | Performance et finition | 2 / 8 |
| M7 | Monde vivant : eau, traces, végétation réactive, destruction | 20 / 36 |
| M8 | Assets et parc de véhicules (sélection, qualité, intérieurs) | 1 / 6 |

## M0 — Socle technique et suivi

- [x] T001 · Plugins et skills Anthropic pour Unreal et Unity (Unity désactivé ensuite à la demande)
- [x] T002 · Cadre de reprise pour les agents (AGENTS.md, journal, suivi outillé)
- [x] T003 · Module C++ : planète, personnage, véhicules, recentrage
- [x] T004 · Restaurer `SandboxCharacter_CMC` (commit b6839eb) — C1
- [x] T041 · Documents d’ingénierie : README, changelog, SemVer, domaine, specs, sécurité, performance — F1, F4, F5, F6
- [x] T042 · Tests d’automatisation de `PlanetShape` — F2
- [x] T043 · Flux Git : commit sur branche d’agent, rebase, fusion dans `master` — F3 (après T042)
- [ ] T081 · Coordination multi-agents, reprise et neutralité fournisseur — F10, F11
- [x] T082 · Extensions du marketplace Anthropic — F9
- [x] T095 · Audit complet : fonctionnalités, SBOM, évaluation et spec (R48) — F8
- [x] T111 · Usine P1 : preuve et réservation rattachées à une révision Git — F13
- [ ] T116 · Usine : dossier factory/ exportable, inventaire déterministe d'un projet (étape 1), testé hors du dépôt — F14
- [ ] T117 · Usine : matrice de couverture et vérité des tâches (étapes 5 et 6), testées — F15
- [ ] T118 · Usine : rétro-spécifier une fonctionnalité de ce projet sans donner docs/ à l'agent, comparer à la réponse attendue — F15

## M1 — Premier jouable : la planète se voit et se parcourt

- [x] T005 · Matériaux terrain et océan — A1, A5
- [x] T006 · Liste des espèces de végétation Nanite — B3, E7
- [x] T007 · Carte `PlanetExplorer` : ciel, nuages, lumière, Lumen, mode de jeu, carte par défaut — A2, A3, A4
- [x] T009 · Vérifier en jeu relief, océan, biomes, végétation ; captures sol et orbite — A1, A4, A5, B1, B2, B3 (après T005)
- [x] T010 · Vérifier en jeu marcher, courir, sauter, s’accroupir, traversée — C2, C6 (après T005)
- [ ] T011 · Vérifier le tour de planète (recentrage, gravité, filet de sécurité) — D6 (après T010)
- [ ] T045 · Point de départ tempéré (loin de la limite des neiges) — B2
- [x] T094 · Rejeu de scénarios clavier et souris à pas fixe, avec métriques — F12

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
- [~] T058 · Disposition clavier détectée (QWERTY/AZERTY) à pied et en véhicule — E9 **[Claude]**
- [x] T059 · Dérapage au frein à main (pneus arrière, couple, aide au contre-braquage) — D8
- [~] T060 · Personnage au volant : sièges, pose assise, entrée et sortie — D9 **[Claude]**

## M4 — Richesse des environnements

- [ ] T024 · Sol détaillé : cailloux, branches, troncs, souches, fleurs — B4 (après T009)
- [ ] T025 · Vent sur la végétation — B5 (après T009)
- [ ] T026 · Végétation et relief lointains (imposteurs ou HLOD maison) — B9 (après T009)
- [ ] T027 · Fonds marins peuplés — B6 (après T016)
- [ ] T028 · Points d’intérêt PCG : camp, quai, piste, ruines — B7, E7 (après T009)
- [ ] T029 · Sons par biome et effets Niagara (pollen, feuilles, embruns, poussière, propulseurs) — B8, E7 (après T009)
- [ ] T030 · Personnage MetaHuman (Kellan) — E7 (après T010)
- [x] T047 · `PlanetDetail` : horizon, paliers et délestage (tests d’abord) — E4, E8
- [ ] T048 · Brancher horizon, budgets et cache sur le monde ; compteurs à l’écran — E2, E8 (après T047)
- [ ] T049 · Paliers P4-P5 : sol à 30 cm près du joueur, galets, coquillages — B4, B10 (après T047)
- [ ] T067 · Rivières, lacs et cascades déterministes (tests d’abord) — B11
- [ ] T068 · Grottes : entrées dans les falaises et volumes intérieurs — B12
- [ ] T069 · Déserts, dunes et canyons identifiables — B13
- [ ] T070 · Tenues et accessoires du personnage — C13
- [x] T076 · Tapis d’herbe dense autour du joueur — B14
- [ ] T079 · Étude de la démo Unity et des tutoriels, compétence de veille — B15, F8
- [x] T083 · Herbe à perte de vue : anneaux lointains — B14
- [x] T086 · Herbe rase par plaques et ombres du feuillage figées (R41) — B14

## M5 — Rendu photoréaliste

- [ ] T031 · Référence visuelle : éclairage, exposition, étalonnage type caméra réelle — A2, A3 (après T009)
- [ ] T032 · Matériaux haute qualité : relief (displacement Nanite ou POM), mouillé, transitions — A1 (après T031)
- [ ] T033 · Eau : réflexions, réfraction, rivage — A5 (après T031)
- [ ] T034 · Rendu sous-marin — A6 (après T016)
- [ ] T035 · Chasse aux défauts : LOD, apparitions, objets flottants, scintillement — A7 (après T009)
- [ ] T046 · Neige trop brûlée et nuages granuleux — A2, A3, A4
- [ ] T050 · Vagues partagées mer/sable et sable mouillé, grain dans le matériau — A5, A8 (après T049)
- [ ] T051 · Champ de vent unique : herbe, arbres, rafales sur les pentes — B5, B10 (après T049)
- [ ] T071 · Revoir l’ombrage de l’eau (Single Layer Water, profondeur, écume de rivage) — A5
- [ ] T072 · Sous l’eau : brouillard, teinte, collision de caméra — A5
- [ ] T073 · Orbite : planète lisible et atmosphère en EVA — A5
- [x] T078 · Eau transparente à turbidité variable — G8

## M6 — Performance et finition

- [ ] T008 · Aperçu éditeur : aucune tuile générée fenêtre en arrière-plan — B1 (après T007) — en jeu : 546 tuiles ; non bloquant
- [ ] T036 · HUD minimaliste vérifié (action, oxygène, propulsion) et aide des touches — E1, E6 (après T010)
- [ ] T037 · Mesures images/s et à-coups : forêt, vol, orbite ; réglages — E2, E3, E4 (après T009)
- [x] T038 · Retirer les autres systèmes de déplacement après contrôle des références — C1 (après T010)
- [ ] T039 · Essai d’endurance de 15 minutes sans erreur — E5 (après T037)
- [ ] T040 · Documentation finale et bilan des critères — E5 (après T039)
- [x] T080 · Profilage Unreal Insights outillé — E10
- [ ] T112 · Mesurer le recentrage en jeu (rayon 3 km) : verticale, physique, animations

## M7 — Monde vivant : eau, traces, végétation réactive, destruction

- [x] T061 · Océan Gerstner : vagues, écume, reflets, vent ; même fonction pour la flottaison — G1, A5
- [ ] T062 · Sillages, éclaboussures et ondes autour du personnage et des objets — G2, B8
- [x] T063 · Traces dans la neige et le sable (cible de rendu locale) — G3
- [ ] T064 · Végétation écartée par le joueur et les véhicules (WPO) — G4, B5
- [ ] T065 · Fauchage des plantes et dégâts aux arbres — G5
- [ ] T066 · Rochers et falaises destructibles en Geometry Collections — G6
- [x] T074 · Cheveux longs simulés et vent commun sur la végétation — C14, G4
- [ ] T075 · Vêtements réagissant au vent (Chaos Cloth) — C15
- [ ] T077 · Courants marins : houle, rivages, écume — G7
- [x] T084 · Ambiance sonore synthétisée : vent, ressac, grondement sous-marin — B8
- [x] T085 · Rivières au niveau de la mer et réparation de l'océan — B11, G7
- [x] T087 · Particules en suspension : pollen, feuilles, neige — B8
- [x] T088 · Climat et quatorze biomes dans la forme de la planète (testés) — G9, G10
- [x] T089 · Sol, relief et végétation propres à chaque biome — G9
- [x] T090 · Météo en jeu : ciel, pluie, brouillard, neige, température — G10
- [ ] T091 · Végétation sous-marine — G11
- [ ] T092 · Faune : table des espèces et déplacements (mer, terre, air) — G12, G13, G14
- [x] T093 · Veille plugins et contenus : biomes, météo, faune — F8
- [x] T096 · Règles d'humidité et de neige par matière (PlanetWetness, testées) — G15
- [x] T097 · Sol mouillé, desséché et enneigé (matériau du terrain) — G16
- [x] T098 · Végétation et roches mouillées, desséchées et enneigées — G17
- [~] T099 · Personnes, animaux, véhicules et objets mouillés et enneigés — G18 **[Claude]**
- [x] T100 · Eau trouble et teintée selon la profondeur et le lieu — G19
- [ ] T101 · Agrandir la planète : mesurer l'étendue de chaque biome, choisir le rayon, ajuster relief, atmosphère et nuages — G20
- [x] T102 · Graine de la partie : ligne de commande et un seul tirage pour tout le monde procédural — E12
- [x] T103 · Menu de lancement : graine, contrôles, départ — E11
- [x] T104 · Spec du système solaire (corps, échelles, voyage, types de planètes) avant tout code — G21, G22
- [ ] T105 · Lune explorable : premier second corps, voyage et atterrissage — G21
- [ ] T106 · Types de planètes générés par la graine et système solaire — G22, G21
- [x] T107 · Panneau d'informations du HUD : milieu, déplacement, vent, précipitations, courant, lumière — E13
- [ ] T108 · Orbites, rotations et repères de référence (corps purs et testés) — G23
- [x] T109 · Entrée atmosphérique : échauffement et traînée de feu — G24
- [x] T110 · Chute libre : le personnage reste en pose en T (animation de chute absente au-delà d'un saut ordinaire)
- [ ] T113 · Essai de bruit multi-échelle : C++ actuel contre FastNoise2 (vitesse, déterminisme) — D12 (après T104)
- [~] T114 · Origine flottante : coordonnées à trois étages, sauts près d'un corps, continue dans l'espace — D13 (après T104) **[claude]**
- [ ] T115 · Échelle 1 % : rayons et distances des corps, planète de 64 km — D11 (après T104)

## M8 — Assets et parc de véhicules (sélection, qualité, intérieurs)

- [x] T052 · Inventaire des assets locaux, Cargo, Fab et moteur (agent explorateur) — A9, F7
- [ ] T053 · Registre des assets (source, licence, note qualité) et règle d’admission — A9, F7
- [ ] T054 · Critique visuelle : captures comparées à des références, garder ou écarter — A9
- [ ] T055 · Importer les kits KitBash3D via Cargo et les convertir (Nanite, matériaux) — A9, B7
- [ ] T056 · Véhicules terrestres finis avec intérieur : vélo, moto, voiture, course, buggy — D10
- [ ] T057 · Hélicoptère, avion, vaisseau, bateau, sous-marin finis avec intérieur — D10, D2, D3
