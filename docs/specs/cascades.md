# Spec : hydrographie procédurale (rivières, lacs, cascades, érosion)

Demandes : R88 (précise R82 et R24) · Critères : B11, B1 · Tâches : T067, liée à T178

## But
Des rivières naissent sur les sommets et descendent jusqu'à l'océan, en creusant le relief. Les vallées, les lacs et les
cascades en sont la conséquence, et non des formes posées à la main. Tout découle de la graine et des paramètres de la
planète (R84).

## Constat
Rien n'existe : toute l'eau est la nappe de mer au rayon de la planète. Les « rivières » de `PlanetShape::Height` sont
des chenaux creusés à -2,5 m suivant un bruit ; elles ne coulent pas. La forme actuelle est une somme de bruits évaluée
point par point, qui ne peut savoir ni d'où vient l'eau ni où elle va.

## Approche
1. **Relief brut** en mètres réels (montagnes, plaines, fonds), d'après les paramètres.
2. **Grille hydrologique** grossière sur la sphère (cube-sphère), calculée à la génération de la planète :
   - remplissage des creux (« priority-flood ») : chaque case a un écoulement jusqu'à la mer, les creux deviennent des
     lacs avec un déversoir ;
   - direction de plus forte pente, puis cumul du débit d'après la surface drainée et l'humidité du climat ;
   - **érosion** itérée d'après le débit et la pente (loi de puissance du courant), adoucissement des versants trop
     raides, dépôt dans les plaines et aux embouchures.
3. **Tracé des cours** tiré de la grille, puis méandres et affluents fins ajoutés au niveau local.
4. **Hauteur finale** : relief brut, abaissé par l'érosion (interpolée), lit creusé d'après la distance au tracé, petit
   détail.
5. **Cascade** là où le profil du lit garde une rupture de pente (au moins 3 m sur 5 m), notamment en roche dure.
6. **Eau** : ruban par tuile au niveau local, nappe tombante, écume, embruns et son aux chutes. Tout ce qui suppose
   « eau = altitude 0 » passe par `WaterLevel(Dir)` : nage, courant, caméra, bateau, humidité et neige, véhicules,
   végétation, matériau du sol.

## Coût et limite
À 100 km de rayon, des cases de 150 m font environ 6 millions de cases : quelques secondes de calcul sur plusieurs
cœurs et une centaine de mégaoctets, à mesurer. Des cases plus fines imposent un calcul par bassin à la demande. À
décider sur mesure à 3 km puis 30 km.

## Critères d'acceptation
- Étant donné une graine et des paramètres, alors le réseau est identique d'un lancement à l'autre.
- Étant donné un cours quelconque, alors son niveau ne remonte jamais et il finit dans la mer ou dans un lac qui déborde
  vers elle.
- Étant donné la planète de départ, alors les grands fleuves naissent à plus de la moitié de la hauteur maximale.
- Étant donné l'érosion activée, alors les vallées sont plus basses que leurs crêtes voisines le long des cours, et la
  pente moyenne du lit diminue de la source à l'embouchure.
- Étant donné un nageur dans une rivière d'altitude, alors il nage, le courant l'entraîne et la neige ne le couvre pas.
- Étant donné une rupture de pente sur un cours, alors une cascade y est visible et audible.

## Tests
Automatiques, d'abord : remplissage des creux, direction et cumul, érosion (bornes, stabilité, déterminisme), tracé,
chutes, `WaterLevel`. En jeu : source, confluent, lac, cascade vue d'en bas, d'en haut et d'avion, embouchure.

## Ordre
Les étapes 2 à 4 font partie de la forme paramétrique (T178) : elles se développent ensemble, d'abord à 3 km, où le
calcul est immédiat, puis aux grandes tailles. L'eau des cours et les cascades viennent ensuite.

## Hors périmètre
Simulation d'eau en temps réel, crues, marées, rivières souterraines.
