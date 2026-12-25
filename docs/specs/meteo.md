# Météo vécue : pluie, neige, rafales, orages, feuilles

Demandes D200 à D202, règles R149 à R151, critère G28. Tâches T302 (pluie et neige), T303 (rafales, tempête), T304 (foudre), T305 (feuilles), T281 (éclats limités).
Le temps qu'il fait en un lieu vient toujours de `PlanetWeather` (fonction de la graine, du lieu et de l'heure).

## Pluie et neige (`PlanetFalling`, `M_Falling`)

- Elles tombent partout où l'œil est dehors, dans une atmosphère et hors de l'eau, quel que soit l'engin.
- La carte graphique place chaque goutte dans une boîte qui suit l'œil, en deux couches (15 m et 60 m). Un trait suit la vitesse de la goutte vue de l'œil.
- Rien ne tombe à travers un toit, un rocher ou une cabine.

- Quand la caméra touche la tête, seul ce que le personnage porte se masque ; la pluie, la neige et la poussière restent (`IsWorn`).

## Rafales et tempête (`PlanetStorm`)

- Un seul vent pour les plantes, les cheveux, la pluie, les feuilles, les sons et les engins : `AirWind`. Il souffle de 2 à 6 m/s par beau temps, en
  rafales irrégulières ; dans la tempête, 11 m/s avec des rafales de 27.
- La houle garde son vent propre, lent, et grossit jusqu'à 1,75 fois en une minute environ quand la tempête dure.
- Certains fronts de forte pluie portent une tempête, par cellules plus petites et plus rapides que le front.

## Foudre

- Un éclair toutes les 40 s environ en marge d'une tempête, toutes les 6 s au cœur ; quatre sur dix frappent le sol, la plupart loin.
- Un coup proche tombe à 45 m au moins du joueur, sur l'arbre le plus haut des alentours s'il y en a un : l'arbre fume ou brûle. Les animaux s'enfuient.
- Le tonnerre arrive après l'éclair, à 343 m/s, sec de près, sourd de loin, et on ne l'entend plus au-delà de 12 km.
- **Sécurité** : jamais plus de trois éclats par seconde, tous coups confondus (`FLimiter`) ; `planet.Flashes 0` garde l'orage sans éclat.

## Feuilles (`M_FallingLeaf`)

- Quelques-unes tombent sous les arbres par temps calme, beaucoup plus en rafale, en deux couches (700 à moins de 7,5 m de l'œil, 2 600 jusqu'à 30 m, au plus fort) ; leur nombre dépend du biome. Aucune sur les mondes sans vie.

## Vérification

Essais `RainStaysInSight`, `Gusts`, `Lightning`, `StormWeather`. En jeu : `sh Scripts/agent/rain_look.sh`, `sh Scripts/agent/storm_look.sh`.
Console : `planet.Weather 4` (orage), `5` (tempête de neige).
