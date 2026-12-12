# Changelog

Format [Keep a Changelog](https://keepachangelog.com/fr/), versions [SemVer](https://semver.org/lang/fr/).

## [Non publié]

## [0.1.0] - 2026-12-12

Première base. Compile, 4 tests passent ; en jeu seuls le terrain, la végétation, la marche, le saut et la
vue orbitale sont vérifiés.

### Ajouté
- Planète procédurale 3 km : niveaux de détail, collision, océan, biomes, végétation instanciée, recentrage.
- Personnage : glissade, nage en surface, escalade, ragdoll, véhicules, vue orbite, HUD minimal.
- Bateau, avion et hybride (code, maillages à faire) ; voitures du modèle Véhicule d'Epic.
- Matériaux terrain et océan, carte `PlanetExplorer`.
- Cahier des charges, suivi outillé, règles d'ingénierie, tests d'automatisation de la forme de la planète.

### Corrigé
- Calotte neigeuse trop étendue et point de départ enneigé ; relief hors des bornes annoncées.

### Modifié
- `SandboxCharacter_CMC` revient à sa version d'avant la modification des axes de déplacement.
- Carte par défaut : `PlanetExplorer`.
