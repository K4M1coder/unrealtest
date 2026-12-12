# Journal

## Reprendre ici

0.1.0 jouable : carte `PlanetExplorer`, terrain, végétation, voitures, marche, saut, orbite (captures dans
`docs/captures/`). Tests 4/4. Restent non vérifiés : glissade, nage, escalade, conduite, tour de planète.
Prochaine tâche : `python Scripts/agent/tasks.py next` (T010 puis découpage du composant personnage).

## Entrées (la plus récente en haut)

### 2026-12-12 — Claude (ingénierie et premier essai en jeu)
- Règles d'ingénierie, domaine, specs, README, changelog, version 0.1.0, critères F.
- Premier PIE : personnage au sol, 546 tuiles, 9 000 à 19 000 instances, voitures, ~51 images/s (indicatif).
- TDD sur `PlanetShape` : neige à 30 % des terres et relief hors bornes ; corrigés, 4/4 tests.
- La carte doit être reconstruite (`build_map.py`) quand le point de départ change.
- Incident Git : signature 1Password refusée une fois puis changement de branche éditeur ouvert (fichiers
  verrouillés). Aucune perte ; trois `.uasset` non commités d’avant session restaurés depuis leur sauvegarde.

### 2026-12-12 — Claude (cahier des charges et suivi)
- Demandes R12-R16 ajoutées : rendu Unrecord, richesse GTA 6 / Genesis, déplacements Apex, plongée, EVA.
- `docs/CAHIER_DES_CHARGES.md`, `docs/tracking.json`, `Scripts/agent/tasks.py` ; TASKS et CRITERIA générés.
- Carte créée (38 espèces) ; la capture montre ciel et nuages mais pas de terrain (0 tuile).

### 2026-12-12 — Claude (suite)
- Module complet compilé (code de sortie 0). `SandboxCharacter_CMC` restauré (b6839eb) ; il ne contient pas
  `BP_PlanetaryWalkComponent`. Les deux voitures Chaos se chargent.
- Manquent aux voitures : textures de carrosserie de la sportive, quelques assets d'interface non critiques ;
  `SM_SportsCar` n'a aucune collision simple.
- `ProceduralPlanet` transmet le centre de chaque tuile au matériau (CustomPrimitiveData 0-2).
  **À recompiler** (éditeur fermé) avant de juger le texturage.
- Matériaux créés : terrain 613 instructions, océan 319.

### 2026-12-12 — Claude
- Gameplay : `PlanetCharacterComponent`, `PlanetCraft`, recentrage de la planète, falaises.
- Modèle Véhicule d'Epic copié dans `Content/Vehicles` et `Content/VehicleTemplate`.
- Première version du module compilée ; unity build désactivé dans `TerrainDesigner.Build.cs` (conflit de noms).
- `bRemoteExecution=True` ajouté à `DefaultEngine.ini`.
- Décision : garder le personnage CMC (déjà : sprint, accroupi, saut, traversée, `Ragdoll_Start/End`).
- Aucune anim de nage/escalade dans le projet : à générer. Glissade : `Animations/Slide`, montages en `DefaultSlot`.
- Les `.uasset` modifiés au début de session sont sauvegardés (dossier temporaire) et restent non commités.
- Aucun commit fait : l'utilisateur ne l'a pas demandé.
