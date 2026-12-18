Pris par : unreal-assistant, 2026-12-18 23:37

# T184 · Grande planète par défaut (100 km et plus, réglable), planète de 3 km retirée

Lot : L0 · Cible : G20 → 2, D6 → 2, D13 → 2 (niveau 2 = correct : vu en jeu sur la grande planète, testé, aucun défaut bloquant). Ne pas aller au-delà.
Modèle conseillé : opus pour diagnostiquer et relire ; sonnet pour compiler, corriger, mesurer ; haiku pour relever des journaux.

## État de départ (travail d'un agent précédent, NON commité, dans l'arbre de travail)

- Rayon par défaut 100 km (1e7 cm), réglable de 100 à 10 000 km : `FPlanetShape::ChooseRadius` (option `?Radius=km`,
  ligne de commande `-PlanetRadius=km`), champ « Rayon en km » du menu (`ReadRadiusKm`, `NewPlanet(Seed, RadiusKm)`).
- Départ sur la terre ferme à plus de 3 km des côtes (`FindSpawnDirection`) ; `Regenerate` fait `Respawn` puis
  `SpawnVehicles` (véhicules retrouvés après changement de rayon).
- Essai `Planet.LargeSizes` (100, 300, 1000 km) ; essais de graine, menu et carreaux mis à jour ;
  `Tests/PlanetReferenceTests.cpp` supprimé (indexé) ; `Scripts/scenarios/gait.json` aux attentes élargies (non revérifié).
- Non compilé : compteurs de recentrage dans `ProceduralPlanet` (`GetRecenterCount`, `GetLastRecenterMs`,
  `GetLongestRecenterMs`, membres peut-être privés à corriger).
- Non essayés : `Scripts/agent/perf_common.py`, `perf_flight.py/.sh` (D6 : arc d'environ 157 km en avion à 500 m du
  sol), `perf_origin.py/.sh` (D13 : immobile puis marche au départ, au quart de tour et à l'antipode). Les noms d'API
  qu'ils appellent ne sont pas vérifiés.
- Fichiers : `Source/CodexMCPTest/` (`ProceduralPlanet.*`, `PlanetShape.*`, `PlanetHydrology.h`, `PlanetMenu.*`,
  `PlanetCharacterComponent.*`, `Tests/PlanetLargeTests.cpp`, `Tests/PlanetChunkTests.cpp`, `Tests/PlanetSeedTests.cpp`,
  `Tests/PlanetMenuTests.cpp`), `Scripts/scenarios/gait.json`, `Scripts/agent/perf_*`.

## À faire

1. Relire ce travail. La compilation C++ demande l'éditeur fermé (32 Go) : utiliser Live Coding (`LiveCodingToolset`)
   si possible ; sinon écrire dans `questions/` que l'éditeur doit être fermé pour `sh Scripts/agent/build.sh`.
2. `sh Scripts/agent/test.sh` puis `sh Scripts/agent/verify.sh` complet jusqu'à « ok » (scénario compris).
3. Commits signés sans co-auteur, par chemin : (a) rayon, menu, ligne de commande, départ, véhicules ; (b) retrait du
   3 km et `gait.json` ; (c) compteurs et bancs de mesure.
4. Mesures en jeu autonome à 100 km : `perf_flight.sh` (D6 : grand arc sans perte de gravité ni chute sous le sol)
   et `perf_origin.sh` (D13 : aucun tremblement ni dérive loin de l'origine, à-coup de recentrage isolé). Corriger les
   scripts si besoin. Vérifier en jeu qu'à 100 km chaque biome et relief occupe une étendue praticable (G20).
5. Preuves dans `docs/preuves/T184.md` (chiffres, captures).

## Fini quand

`verify.sh` complet ok sur le dernier commit ; `docs/preuves/T184.md` écrit ; rapport `coordination/fait/T184-rapport.md`
avec une note proposée et sa preuve pour G20, D6 et D13.

## Interdits

Suivi (`docs/tracking.json`, `PROGRESS.md`, `CAHIER`, `DEMANDES`), `factory/`, carte `Planet_3km`, Mover, gravité
radiale, désactiver la signature des commits, pousser.
