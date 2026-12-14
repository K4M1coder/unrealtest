# Spec : rivières d'altitude et cascades

Demandes : R82, R24 · Critères : B11 · Tâches : T067

## But
Des rivières descendent des hauteurs jusqu'à la mer, forment des lacs dans les creux et tombent en cascades qu'on trouve
sans chercher longtemps.

## Constat
Rien n'existe : toute l'eau est la nappe de mer au rayon de la planète. Les « rivières » de `PlanetShape::Height` sont des
chenaux creusés à -2,5 m, sous 14 à 32 m d'altitude seulement ; elles ne coulent pas et ne tombent de nulle part.

## Règles
- **Réseau tracé à l'initialisation**, déterministe : des sources en altitude et humidité, puis descente de la plus forte
  pente sur le relief jusqu'à la mer. Un creux se remplit en lac jusqu'à son débordement. Deux cours qui se rejoignent
  n'en font qu'un.
- Le niveau de l'eau ne remonte jamais vers l'aval. La largeur et la profondeur croissent avec le nombre d'affluents
  (2 à 20 m de large, 0,3 à 3 m de profond).
- `Height` creuse le lit d'après la distance au tracé (index spatial, coût borné).
- **Cascade** là où le lit perd au moins 3 m sur 5 m ; les marches de falaise existantes (11 m) en fournissent.
- **Trouvables** : au moins une à moins de 1 km du départ (à confirmer), et `visit.py` / `water:waterfall` y conduit.
- Rendu : ruban d'eau par tuile (même matériau que la mer, au niveau local), nappe tombante, écume et embruns au pied,
  son.
- Toutes les règles qui supposent « eau = altitude 0 » passent par `WaterLevel(Dir)` : nage, caméra sous l'eau, bateau,
  humidité et neige (R76), véhicules, végétation, matériau du sol.

## Critères d'acceptation
- Étant donné une graine, alors le réseau est identique d'un lancement à l'autre.
- Étant donné un cours quelconque, alors son niveau ne remonte jamais et il finit dans la mer ou un lac qui déborde.
- Étant donné la graine de départ, alors une cascade d'au moins 5 m existe à la distance convenue.
- Étant donné le personnage dans une rivière à 100 m d'altitude, alors il nage, le courant l'entraîne et l'eau ne le
  couvre pas de neige.
- Étant donné la génération d'une tuile, alors le surcoût des rivières reste sous 10 %.

## Tests
Automatiques, d'abord : tracé (déterminisme, descente, arrivée), détection des chutes, `WaterLevel`, creusement borné.
En jeu : source, confluent, lac, cascade vue d'en bas, d'en haut et d'avion ; nage à travers un changement de tuile.

## Dépendances
- **T178** : longueurs, nombre de cours et hauteur des chutes dépendent du rayon et du relief ; à 3 km avec 200 m de
  relief les chutes restent rares. Le tracé et ses tests peuvent s'écrire avant, sur n'importe quel rayon ; à 100 km il
  faudra le calculer par région à la demande et non pour toute la planète à l'initialisation (frontières de région à
  rendre cohérentes).
- T174 : matériau d'eau. T068 (falaises) et T178 étape 1 (collision en altitude).

## Hors périmètre
Grottes, érosion, simulation d'écoulement, crues.

## Questions au titulaire
1. « Facile à trouver » : une près du départ, un repère au HUD, ou la densité suffit-elle ?
2. Hauteur des grandes chutes (dizaines ou centaines de mètres) : elle dépend de la hauteur du relief retenue.
