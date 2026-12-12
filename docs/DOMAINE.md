# Modèle du domaine

## Contextes

| Contexte | Responsabilité | Code | Dépend de |
|---|---|---|---|
| Planète (cœur) | forme, relief, océan, biomes, à partir de la graine | `PlanetShape` | rien |
| Monde | tuiles, niveaux de détail, collision, végétation, recentrage | `ProceduralPlanet` | Planète |
| Déplacement | états et transitions du personnage | `PlanetCharacterComponent` | Monde |
| Véhicules | engins pilotables | `PlanetCraft`, blueprints Chaos | Monde |
| Interface | HUD et aide | dans `PlanetCharacterComponent` | Déplacement |
| Outillage | suivi, construction des contenus, vérification | `Scripts/` | — |

Le domaine Planète reste pur (ni acteur ni rendu) : c'est lui qu'on teste en premier.

## Vocabulaire

| Terme | Sens |
|---|---|
| Graine | entier qui détermine toute la planète |
| Direction | vecteur unitaire depuis le centre, en repère planète |
| Altitude | hauteur au-dessus du niveau de la mer (cm) |
| Tuile (chunk) | carré d'une face du cube-sphère à un niveau de détail |
| Cellule | zone de végétation chargée autour du joueur |
| Strate | 0 herbe, 1 sous-bois et pierres, 2 arbres et rochers |
| Recentrage | rotation de la planète pour que la verticale du joueur reste Z |
| Palier (P0-P6) | niveau de détail selon la distance au regard (spec `niveaux-de-detail`) |
| Délestage | baisse du détail pour tenir un budget |
| Passager (rider) | acteur emporté par le recentrage |
| Action | état de déplacement hors marche standard : glissade, nage, escalade, ragdoll, conduite |

## Dette connue

- `ProceduralPlanet` crée aussi les véhicules et équipe le personnage : à sortir du contexte Monde.
- `PlanetCharacterComponent` réunit toutes les actions et le HUD : à découper avant les déplacements Apex (T044).
