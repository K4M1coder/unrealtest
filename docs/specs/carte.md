# Carte du monde

Demande D185 à D198 (R144), critère E21, tâche T294. Code : `PlanetMap` (vue, dessin, règles ; sans moteur, essayé par `Map.*`), `PlanetMapView`
(écran Slate), `UPlanetCharacterComponent::ShowMap` (points et repère). Film : `sh Scripts/agent/map_look.sh`.

## Commandes

| Action | Clavier et souris | Manette Xbox |
|---|---|---|
| Ouvrir, fermer | M (Échap ferme aussi) | RB à pied ; B ferme |
| Déplacer | glisser | stick gauche |
| Approcher, éloigner | molette, le point sous la souris reste en place | RT, LT |
| Poser un repère | clic, ou clic sur un point pour prendre son nom | A, au centre |
| Enlever le repère | clic droit | X |

## Ce qui est dessiné

- La carte est **calculée depuis la forme de la planète**, la même que celle du relief et des biomes : il n'y a ni image enregistrée ni second
  monde à tenir à jour, et chaque graine, planète ou lune a la sienne.
- Projection azimutale équidistante autour du centre de la vue, nord en haut : les distances depuis le centre sont vraies jusqu'à l'autre bout du monde.
- Largeur : 200 m à toute la planète (628 km pour 100 km de rayon). Mer et lacs selon leur profondeur, terres selon le biome, relief éclairé
  du nord-ouest, courbes de niveau tous les 5, 20 ou 50 m quand la vue fait moins de 25 km.
- Le dessin se fait hors du fil du jeu : une ébauche de 144 points de côté pendant le mouvement, puis 720 quand la vue est au repos.

## Points d'intérêt

| Visible sous | Points |
|---|---|
| toujours | point de départ, joueur avec sa direction, repère |
| 160 km | cascades, volcans |
| 40 km | véhicules, feux de camp allumés par le joueur |
| 24 km | camps, pontons, pistes, ruines, grottes |

Le repère se retrouve dans le monde : un anneau, son nom et sa distance. Il appartient à la planète où il a été posé.

## Limites connues

- Tous les points sont connus d'emblée : rien n'est à découvrir.
- Le jeu continue pendant que la carte est ouverte.
