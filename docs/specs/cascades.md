# Spec : hydrographie procédurale (rivières, lacs, cascades, érosion)

Demandes : R88 (précise R82 et R24) · Critères : B11, B1 · Tâches : T067, liée à T178

## But
Des rivières naissent sur les sommets et descendent jusqu'à l'océan, en creusant le relief. Les vallées, les lacs et les
cascades en sont la conséquence, et non des formes posées à la main. Tout découle de la graine et des paramètres de la
planète (R84).

## Constat
Avant la première version (réalisée le 2026-12-15, preuve `docs/preuves/T067.md`), rien n'existait : toute l'eau est la nappe de mer au rayon de la planète. Les « rivières » de `PlanetShape::Height` sont
des chenaux creusés à -2,5 m suivant un bruit ; elles ne coulent pas. La forme actuelle est une somme de bruits évaluée
point par point, qui ne peut savoir ni d'où vient l'eau ni où elle va.

## Première version (demande du titulaire : commencer bien plus simple)
C'est elle qu'on développe. Le reste de cette spec est la cible possible, par étapes, sans engagement.

1. Une vingtaine de **sources** déterministes en altitude.
2. De chacune, un **tracé** par plus forte pente jusqu'à la mer ou un cours existant.
3. Dans un creux : un **petit lac**, puis reprise au point le plus bas de son bord.
4. **Lit et vallée** creusés le long du tracé, plus larges et profonds vers l'aval : 5 m à 100 m de la source,
   une vingtaine à 10 km, une trentaine à 50 km, 40 m au plus. À la mer, le lit remonte et s'évase sur
   180 m, sauf au pied d'une chute. Les lits du relief se prolongent sous la mer : aucune marche à la côte (testé).
5. **Cascade** là où le lit perd au moins 3 m sur 5 m.
6. Ruban d'eau, nage et niveau d'eau local (`WaterLevel`).

Hors de cette version : grille hydrologique planétaire, érosion simulée, pluie selon le vent, débit, lacs salés, deltas.

Acceptation : même graine, mêmes cours ; un cours ne remonte jamais ; il finit dans la mer, un autre cours ou un lac
qui en ressort ; une cascade visible près du départ.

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

## Règles tirées du cycle de l'eau (voir `docs/veille/hydrographie.md`)
- **Climat** : l'humidité vient du vent et de la mer ; un versant au vent est arrosé, sous le vent il est sec. Le débit
  dépend de cette pluie, pas d'un tirage au hasard.
- **Sources** : affleurement de nappe en pied de versant, tête de vallon, fonte des neiges et glaciers, déversoir de lac,
  tourbière d'altitude. La neige alimente davantage au printemps et en journée ; les nappes soutiennent le débit à sec.
- **Réseau** : un arbre (ordres de Strahler) ; largeur, profondeur et débit croissent avec l'aire drainée ; crêtes entre
  bassins ; fleuve jusqu'à la mer.
- **Profil** : concave ; gorges, rapides et cascades en amont, méandres et bras morts au milieu, plaine, delta ou
  estuaire en aval.
- **Lacs** : avec déversoir (eau douce) ou fermés en région sèche (salés, rivage blanchi).

## Coût et limite
À 100 km de rayon, des cases de 150 m font environ 6 millions de cases : quelques secondes de calcul sur plusieurs
cœurs et une centaine de mégaoctets, à mesurer. Des cases plus fines imposent un calcul par bassin à la demande. À
décider sur mesure à 100 km.

## Critères d'acceptation
- Étant donné une graine et des paramètres, alors le réseau est identique d'un lancement à l'autre.
- Étant donné un cours quelconque, alors son niveau ne remonte jamais et il finit dans la mer ou dans un lac qui déborde
  vers elle.
- Étant donné la planète de départ, alors les grands fleuves naissent à plus de la moitié de la hauteur maximale.
- Étant donné deux versants d'une chaîne, alors celui au vent porte plus de cours que celui sous le vent.
- Étant donné un lac sans déversoir, alors il se trouve en région sèche et son eau est salée.
- Étant donné l'érosion activée, alors les vallées sont plus basses que leurs crêtes voisines le long des cours, et la
  pente moyenne du lit diminue de la source à l'embouchure.
- Étant donné un nageur dans une rivière d'altitude, alors il nage, le courant l'entraîne et la neige ne le couvre pas.
- Étant donné une rupture de pente sur un cours, alors une cascade y est visible et audible.

## Tests
Automatiques, d'abord : remplissage des creux, direction et cumul, érosion (bornes, stabilité, déterminisme), tracé,
chutes, `WaterLevel`. En jeu : source, confluent, lac, cascade vue d'en bas, d'en haut et d'avion, embouchure.

## En service (2026-12-24, T238 et T239)
**Une seule sorte de rivière.** Les anciens chenaux au niveau de la mer, creusés le long d'un bruit dans toutes les plaines, formaient un
labyrinthe de tranchées sans amont ni aval. Il n'en reste que des chenaux de marée sur la frange côtière (de 0,9 à 2,3 km de la côte), à rives
douces (1 pour 12) ; leur courant suit le chenal vers le large (`FPlanetShape::Stream`). Les courants marins s'éteignent dans l'eau teintée.

**Cuvettes.** Une cuvette se remplit jusqu'à son seuil, quelle que soit sa largeur (grilles de 6, 30 puis 120 m) : traversée au fond puis
tranchée au rebord, elle donnait des gorges de 75 m une fois sur deux. L'eau repart juste derrière le seuil ; la cuvette suivante fait son
propre lac. Une rivière qui revient plusieurs fois au même endroit finit dans son lac, comme dans un bassin fermé.

**Vallée.** Sa demi-largeur vaut quatre fois la profondeur d'entaille, de 140 m à 1,5 km. Rive à 13 %, puis versants qui se redressent peu à
peu, inégaux d'un endroit à l'autre. Le terrain autour d'un lac n'est jamais abaissé sous son niveau. Galets sur 1,5 à 5 m, puis végétation
de bord jusqu'à 70 m. Le bord du ruban d'eau plonge de 45 cm sous la berge.

**Départ.** On se pose à 150 ou 270 m d'une chute d'au moins 5 m, sur terrain dégagé, plutôt que de chercher une chute près d'un point fixe.

**Bornes testées** (`Hydrology.StartingPlanet`) : pente de rive médiane sous 0,20 et sous 0,45 pour 95 % ; versants pas plus raides que le
terrain non creusé (0,25 de marge à 95 %) ; plus de la moitié des cours atteint la mer ; aucune eau de mer dans l'intérieur
(`Planet.RiversCutTheLowlands`).

**Limites** : 9 cours sur 22 finissent dans un lac ; pas de confluents sur cette graine ; débit et érosion à faire.

## Ordre
Les étapes 2 à 4 font partie de la forme paramétrique (T178) : elles se développent ensemble, directement
à 100 km (R107). L'eau des cours et les cascades viennent ensuite.

## Hors périmètre
Simulation d'eau en temps réel, crues, marées, rivières souterraines.
