# Spec : univers, échelles, coordonnées (T104)

Demandes : R52, R55, R56, R58, R59, R60 · Critères : G21 à G24, D11 à D13 · Tâches : voir `tracking.json`

## But
Partir d’une planète, voler jusqu’à une lune, une autre planète ou une autre étoile, s’y poser et l’explorer ;
tout vient de la graine.

## Règles demandées
- Étoiles, planètes et satellites à **1 % de leur taille réelle** ; distances à leur étoile réduites d’autant.
- Distances entre étoiles et tailles des galaxies très fortement raccourcies.
- Planètes en orbite et en rotation, satellites autour des planètes ; joueur et véhicules se déplacent par rapport
  à l’étoile, ou au corps dont ils occupent la zone, dans l’atmosphère, au sol et sous le sol.
- Cartes 3D simulées vite à des échelles en puissances de dix, comme des niveaux de détail de la définition.
- Origine flottante, par sauts ou continue.

## Échelles
| Objet | Réel | Dans le jeu (1 %) |
|---|---:|---:|
| Rayon de la Terre | 6 371 km | 63,7 km |
| Rayon de la Lune | 1 737 km | 17,4 km |
| Rayon de Jupiter | 69 911 km | 699 km |
| Rayon du Soleil | 695 700 km | 6 957 km |
| Terre – Lune | 384 400 km | 3 844 km |
| Terre – Soleil | 149,6 millions de km | 1,496 million de km |
| Neptune – Soleil | 4 500 millions de km | 45 millions de km |

**À confirmer** : la demande cite « 6000 km pour la terre », soit à peu près la taille réelle ; la règle des 1 %
donne 64 km. La règle des 1 % est retenue.

Propositions à confirmer (aucun chiffre demandé) :
- entre étoiles voisines : de l’ordre de 400 millions de km (4,2 années-lumière réduites d’environ 100 000 fois) ;
- galaxie : de l’ordre de 1 000 écarts entre étoiles en diamètre ;
- hauteur d’atmosphère à 1 % (environ 1 km, proche de l’actuelle) ; pesanteur au sol gardée réaliste, sans
  lien physique avec le petit rayon ; durées d’orbite et de rotation propres au jeu.

## Coordonnées et origine flottante
- Position vraie en trois étages : secteur de galaxie (entiers), position dans le système (double), position
  locale au corps (double). En double précision et en centimètres, le pas reste vers 0,001 cm à 45 millions de
  km, mais atteint des centimètres bien au-delà : d’où les secteurs.
- La carte graphique et la physique calculent en partie en simple précision : garder le joueur à quelques
  kilomètres au plus de l’origine.
- **Par sauts près d’un corps** (rien ne bouge entre deux sauts, la physique reste stable) ; **continue dans
  l’espace** (le joueur reste à l’origine, les corps sont placés relativement à lui).
- Le recentrage actuel fait déjà tourner la planète sous le joueur pour garder la verticale en Z : il devient le
  cas « corps de référence ». Aucune gravité radiale. Il reste à le mesurer (T112).
- Corps lointains : représentations réduites, placées plus près en gardant leur taille apparente.

## Niveaux de détail en puissances de dix
Galaxie → système → corps → continent → région → terrain proche → détail au sol. Chaque niveau est une fonction
pure de la graine et de la position, n’ajoute que les fréquences plus fines que son parent (pas de saut visible)
et se calcule seul, pour la carte, le HUD ou les essais.

## Outil de bruit : à mesurer avant de choisir
| Candidat | Pour | Contre |
|---|---|---|
| Bruit C++ actuel (`PlanetShape`) | déterministe, testé | un point à la fois |
| [FastNoise2](https://github.com/Auburn/FastNoise2) (MIT) | SIMD, graphe de nœuds, rapide | coordonnées en simple précision ; résultats pouvant varier selon version et jeu d’instructions |
| FastNoise Lite | un seul fichier, simple | moins rapide |
| Calcul sur carte graphique | très rapide pour les niveaux lointains | collisions et essais ont besoin du processeur ; écarts possibles |

Des extensions Unreal pour FastNoise2 existent ([UnrealFastNoise2](https://github.com/DoubleDeez/UnrealFastNoise2)) ;
leur compatibilité avec la 5.9 et leur code restent à vérifier avant tout ajout. Essai (T113) : mêmes cartes,
temps par million de points, identité des résultats d’un lancement à l’autre.

## Types de planètes (tirés de la graine selon la distance à l’étoile et la masse)
| Famille | Types | Sol praticable |
|---|---|---|
| Telluriques | rocheuse sans air, désertique, tempérée, océan, glacée, volcanique, à carbone, noyau de fer | oui |
| Intermédiaires | super-Terre, mini-Neptune | selon le cas |
| Géantes | gazeuse (dont Jupiter chaude), de glace | non : vol dans l’atmosphère seulement |
| Petits corps | naine, astéroïde, comète | oui, pesanteur faible |

Étoiles : naines rouges, jaunes, géantes, naines blanches ; l’étoile fixe la zone tempérée.

## Voyage
Zone d’influence d’un corps : sphère où il sert de repère ; on y entre avec position et vitesse converties,
sans à-coup. Ordre de mise en œuvre : origine flottante (T114), échelle et planète de 64 km (T115), lune (T105),
orbites et repères (T108), autres types (T106).

## Reste à trancher
- Sous terre : grottes à concevoir ; le relief actuel n’est qu’une hauteur par direction.
- PCG d’Unreal ou génération C++ actuelle : la seconde est déterministe et testée, à conserver pour le relief.
- (Réglé) La planète de départ fait 100 km de rayon (R93), les autres corps 1 % de leur taille réelle ; la Lune 17,4 km.
