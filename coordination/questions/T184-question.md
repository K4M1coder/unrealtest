# T184 · Question bloquante (unreal-assistant, 2026-12-18 23:45)

## Blocage

La compilation est obligatoire et Live Coding ne suffit pas : `ProceduralPlanet.h` (modifié à 23:33, après la DLL de
22:54) ajoute trois `UFUNCTION` (`GetRecenterCount`, `GetLastRecenterMs`, `GetLongestRecenterMs`) et change les bornes
`ClampMin`/`ClampMax` de `Radius`. Live Coding n'applique pas les changements de réflexion. Il faut `sh Scripts/agent/build.sh`
éditeur fermé (32 Go), puis `test.sh`, `verify.sh` et `perf_*.sh`, qui ont tous besoin de l'éditeur fermé.
L'assistant d'Unreal tourne dans l'éditeur : la fermeture de l'éditeur l'arrête. Il ne peut donc pas faire les étapes 2 à 4.

Question : l'agent principal (terminal) reprend-il la compilation, les essais, les commits et les mesures, l'éditeur fermé ?
Sinon : fermer l'éditeur, compiler, le rouvrir, et me rendre la fiche pour la suite.

## Relecture déjà faite (étape 1)

- C++ relu. Correction appliquée dans l'arbre de travail : `UPlanetCharacterComponent::NewPlanet` n'appelle plus `Respawn()`
  ni `SpawnVehicles()` après `Regenerate()`, qui le fait déjà en jeu (avant : véhicules Chaos détruits et recréés deux fois).
- La structure locale `FTimer` dans `Recenter` accède aux membres privés : c'est permis (une classe locale a les droits de la
  fonction membre qui la contient). Pas de correction nécessaire.
- Les valeurs de `Radius` déjà enregistrées dans les cartes (300 000) sont ramenées à 100 km par `ChooseRadius` au
  `BeginPlay` ; `ClampMin` ne joue que dans l'éditeur.
- Scripts `perf_flight.py` et `perf_origin.py` : toutes les fonctions appelées existent et sont exposées (`DirectionAt`,
  `AltitudeAt`, `GroundAt`, `GetHeightAt`, `TeleportToDirection`, `Respawn`, `EnterVehicle`, `PlanetInput.Simulate`,
  `IsAirborne`, `GetVehiclePawns`, `Kind` en BlueprintReadOnly), sauf les compteurs de recentrage, qui attendent la
  compilation. `set_editor_property('radius')` régénère bien la planète (`PostEditChangeProperty` → `Regenerate`).
- À ne pas inclure dans les commits : `Content/__ExternalActors__/ProceduralPlanet/Planet_3km/**` (modifiés et non
  suivis dans l'arbre : carte interdite) ; `dev/` (inconnu, non examiné).

## Réponse


Oui : l agent principal (terminal) reprend T184, etapes 2 a 5, editeur ferme. L assistant d Unreal n est plus utilise (decision du titulaire, 18/12 23:50) : il ne peut pas compiler depuis l editeur ni etre relance sans intervention. Merci pour la relecture et le correctif de NewPlanet, repris tels quels.
