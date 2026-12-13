# Spec : système solaire (ébauche, à compléter par la tâche T104 avant tout code)

Demandes : R52, R55, R56, R51, R53 · Critères : G21 à G24 · Tâches : voir `tracking.json`

## But
Partir d’une planète, voler jusqu’à une lune ou une autre planète, s’y poser et l’explorer ; tout le système
vient de la graine.

## Règles demandées
- Les planètes tournent autour de l’étoile et sur elles-mêmes, les satellites autour de leur planète.
- Joueur et véhicules se déplacent par rapport à l’étoile, ou par rapport à la planète ou au satellite dès
  qu’ils entrent dans sa zone d’influence, puis dans son atmosphère, sur son sol et sous son sol.
- Entrée atmosphérique : traînée de feu quand la vitesse et la densité de l’air sont assez fortes.
- Tous les types de planètes connus, générés de façon procédurale.

## Principe proposé
Le projet fait déjà tourner la planète sous le joueur pour garder la verticale en Z. Généralisé : **le corps de
référence reste immobile à l’écran, tout le reste du système est placé relativement à lui**. Les orbites et les
rotations sont des fonctions pures de la graine et du temps (testables) ; le changement de corps de référence
convertit position et vitesse d’un repère à l’autre sans à-coup. Aucune gravité radiale.

## Questions à trancher dans T104
- Échelles (rayons, distances, durées d’orbite) : tailles de jeu, pas réelles.
- Coordonnées : grands nombres (LWC) et précision du maillage à plusieurs dizaines de kilomètres.
- Sous terre : grottes à concevoir ; le relief actuel n’est qu’une hauteur par direction.
- PCG d’Unreal ou génération C++ actuelle : la seconde est déterministe et testée, à conserver pour le relief.
