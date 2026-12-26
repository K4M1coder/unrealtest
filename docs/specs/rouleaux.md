# Spec : rouleaux de bord de mer

Demandes : R80, R143 · Critères : A5, G7 · Tâches : T176, T293

## But
Au bord de l'eau, des vagues se lèvent, déferlent et meurent sur le rivage ; leur taille et leur forme disent le relief
du fond et la grandeur du plan d'eau.

## Règles
- **Taille** selon la longueur d'eau où souffle le vent (fetch `F`, vent `U`), formules JONSWAP limitées par le fetch :
  `g·Hs/U² = 0,0016·√(g·F/U²)` et `g·T/U = 0,286·(g·F/U²)^⅓`. Pour un vent de 7 m/s : 4 cm sur 100 m, 16 cm sur 2 km,
  1,1 m sur 100 km.
- **Forme** selon la pente du fond `tanβ` et la cambrure `H/L` (nombre d'Iribarren `ξ = tanβ / √(H/L)`) :
  `ξ < 0,5` déversant (mousse qui s'étale sur une plage plate), `0,5 à 3,3` plongeant (le rouleau), `> 3,3` gonflant
  (la vague monte sur la paroi sans casser).
- **Déferlement** quand `H ≥ 0,78 × profondeur` ; ensuite la hauteur suit la profondeur jusqu'à zéro.
- Les crêtes arrivent parallèles au rivage, à la période `T`, en trains irréguliers.
- Sous 10 cm de hauteur, pas de rouleau : un simple clapot et son liseré.
- **Continuité** (T248) : la hauteur des rouleaux et la pente moyenne se lisent sur une grille commune à la planète (`PlanetRollers`),
  la période est la même pour tout un monde. Deux carrés de mer voisins sont donc d'accord à leur bord (testé). Une mare derrière la
  plage n'a pas de rouleau.
- **Écume** (T251) : elle s'efface avec l'épaisseur d'eau (2 à 18 cm), jamais coupée net par le sable, et n'a aucun motif régulier.
  Écume et rouleaux sont réduits là où un fond irrégulier serre les crêtes, pour l'image comme pour ce qui flotte. Ce choix est porté par les sommets, jamais par une dérivée de pixel,
  qui change à chaque triangle.
- **Embruns** : un voile arraché aux crêtes, transparent et inégal, jamais des boules.
- La même fonction donne la surface au shader, à la nage, aux bateaux et au sable mouillé (spec `niveaux-de-detail`).

## La lame en relief (T293)
Une hauteur au-dessus du fond peut se dresser, jamais se replier. Autour du point de rivage le plus proche (60 m), chaque crête reçoit donc sa
propre peau (`PlanetCurl`) :
- **Bande de rivage** : 81 lignes de 84 points (1,6 m × 1 m), du sable vers le large. Profondeur et hauteur au large sont lues dans les sommets mêmes de l'océan
  (`AProceduralPlanet::SurfAt`), quelques lignes par image.
- **Position des crêtes** (`Travel`) : le temps que met la vague à parcourir la bande, depuis le bord de l'eau, lissé d'une ligne à l'autre. La formule de
  `PlanetSurf`, qui suit la pente locale, serrait puis effaçait les crêtes dès que le fond était irrégulier. Ces rouleaux la remplacent dans la bande, en fondu
  entre 43 et 59 m ; le large et les côtes lointaines gardent l'ancienne. Une mare derrière le sable n'en a pas.
- **Un seul calcul** : l'image `RT_PlanetSurf` donne la bande au shader de l'océan, `UPlanetCurl::LiftAt` la donne à `SeaHeightAt` (nage, bateaux, embruns).
- **Âge** (`Age`) : 0 quand la vague dépasse 0,78 × la profondeur, 1 quand la lèvre touche l'eau. Elle tombe à la vitesse d'une pierre (`√(2H/g)`, étiré de
  moitié) pendant que la vague avance à `√(g·d)`. L'âge varie le long de la crête : la vague se ferme par morceaux.
- **Section** (`Section`) : le front se raidit, la lèvre part à l'horizontale et tombe en parabole au-dessus d'un creux, puis tout devient un rouleau d'écume.
  Portée de la lèvre : 0,45 hauteur sur une plage plate, 1,25 sur un fond raide (`Throw`).
- **L'océan fait place** : autour de la crête il s'abaisse à son creux (`Room`, `FStrip` dans `build_materials.py`) ; la peau dessine ce qui s'y dresse, à la hauteur
  qui porte le nageur et les bateaux. Seule la lèvre, devant la crête, ne porte rien.
- Mer de moins de 25 cm au large, eau douce, vague gonflante : pas de peau, l'ancien rouleau.
- Matière : `M_PlanetCurl`, le shader même de l'océan, dont la peau porte les données de sommet ; seules la normale et l'écume viennent du maillage. Réglage d'essai : `planet.Curls` (0 ou 1).

## Critères d'acceptation
- Étant donné un lac de 200 m, alors aucun rouleau ; étant donné une côte face au large, alors des rouleaux d'au moins
  50 cm par vent établi.
- Étant donné deux côtes de même exposition, l'une plate et l'autre raide, alors la première déverse et la seconde non.
- Étant donné un rivage, quand on le suit, alors les crêtes restent parallèles à la côte à 30° près.
- Étant donné le personnage dans le déferlement, alors la surface vue et la surface qui le porte coïncident à 20 cm près.

## Tests
`UnrealMCPTest.Waves.CurlSection` et `CurlPlace` ; images et coût : `sh Scripts/agent/curl_look.sh`. Automatiques, d'abord : hauteur et période selon le fetch, type de déferlement selon `ξ`, limite par la profondeur
(fonctions pures dans `PlanetWaves`). En jeu : plage plate, côte raide, lac, rivière, vus de la rive et de 30 m.

## Ce qu'il faut ajouter
- Par sommet d'eau : direction et distance du rivage, pente du fond, fetch (le canal alpha de la couleur est libre ;
  le reste demande des coordonnées de texture). La profondeur y est déjà, bornée à 15 m.

## Dépendances
- **T178** : la planète de 100 km est en service ; régler l'habillage à cette taille.
- **T177** : partage le fetch et l'état de la mer ; le faire avant.
- T174 : normales et écume.

## Hors périmètre
Simulation de fluide, ressac le long des parois, embruns en particules (à voir ensuite).

## Question au titulaire
Le déferlement doit-il bousculer le nageur et les bateaux, ou rester un décor qui les soulève ?

## Passage de relais (25 décembre)

La nappe traverse d'abord la mer avec la même forme qu'elle, puis la mer se creuse pendant que la lèvre se forme (`Handed`). Sous 20 cm de
hauteur il n'y a plus de nappe. Le numéro d'une vague peut être négatif au début d'une partie : `Slot` le ramène dans les six places.
