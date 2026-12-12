# Spec : forme de la planète

Demandes : R2, R3 · Critères : B1, B2, F2 · Tâches : T008, T009, T042
(Spec rédigée après le code de la première version.)

## But
Une planète variée, toujours identique pour une même graine.

## Règles
- Rayon (niveau de la mer) 3 km ; relief jusqu'à 200 m ; fonds jusqu'à 60 m.
- Biomes : sous l'eau, plage, désert, prairie, forêt, roche, neige.
- Le point de départ est sur la terre ferme, assez plat et hors de la neige.
- La neige se limite aux pôles et aux sommets : 2 à 20 % des terres.

## Critères d'acceptation
- Étant donné la même graine, quand on interroge la même direction, alors la hauteur est identique.
- Étant donné deux graines différentes, alors les reliefs diffèrent.
- Étant donné une direction quelconque, alors la hauteur reste entre les bornes et les poids entre 0 et 1.
- Étant donné une graine, quand on cherche le point de départ, alors il est au-dessus de l'eau.
- Étant donné une hauteur négative, alors le biome est « sous l'eau ».
- Au moins 1 % des terres est trop raide pour marcher (falaises à escalader).

## Tests
`Source/CodexMCPTest/Tests/PlanetShapeTests.cpp`. Aspect des biomes : en jeu.

## Hors périmètre
Grottes, rivières.
