# Spec : planète de 200 km de diamètre

Demandes : R83 (remplace les 64 km de R58 pour la planète de départ) · Critères : D11, G20 · Tâches : T178

**État : en service.** Le rayon par défaut est de 100 km (réglable de 100 à 10 000 km). La planète de 3 km est supprimée
(R107) : les colonnes et étapes « 3 km » ci-dessous racontent l'étude du 14/12 et ne sont plus à refaire. Les facteurs
`Scale` et `Rise` gardent leurs unités de bruit (`ShapeUnit` 3 km, `ReliefUnit` 200 m), qui ne décrivent aucune planète.

## But
Le joueur explore une planète de 100 km de rayon aussi détaillée sous ses pieds que celle de 3 km, sans trou, sans
tremblement et sans écran de chargement.

## Ordres de grandeur

| | 3 km | 100 km |
|---|---:|---:|
| Surface | 113 km² | 125 700 km² (× 1 111) |
| Tour | 19 km | 628 km |
| Horizon, œil à 1,7 m | 100 m | 580 m |
| Sommet de 200 m visible jusqu'à | 1,1 km | 6,3 km |
| Niveau de quadtree pour ~2,3 m par sommet | 6 | 11 |
| Maille des tuiles racines (niveau 3) | 18 m | 610 m (flèche de corde 47 m) |
| Pas d'un flottant 32 bits au bout du rayon | 0,03 cm | 1 cm |

## Ce qui casse, par endroit du code

| Sujet | Constat | Effet à 100 km |
|---|---|---|
| Carte | `build_map.py` enregistre la position de la planète (`z = -rayon`), l'atmosphère (`bottom_radius=2.99`) et les nuages | joueur à l'intérieur de la planète : **carte à reconstruire** |
| Fréquences (`PlanetShape`) | tout le bruit porte sur la direction unitaire | détail de 7 m → 240 m, collines de 230 m → 7,7 km, montagnes de 400 m → 13 km pour la même hauteur : sol plat, plus de falaises, rivières et lacs 33 fois plus larges |
| Bruit d'Unreal | `PerlinNoise3D` se répète tous les 256 pas et calcule en flottant | à fréquences fixées en mètres, le détail de 7 m se répète tous les 1,8 km |
| Volcans | 4, rayon 400 m | introuvables sur 125 700 km² |
| Quadtree | `MaxLevel = 6` (borne `ClampMax = 9`), racines au niveau 3 | il faut le niveau 11 |
| Découpe et collision | `Resolve` mesure la distance au **niveau de la mer** ; collision seulement aux niveaux `MaxLevel - 1` et `MaxLevel` | marge de 330 m au dernier niveau : sur un relief plus haut, pas de sol solide. **À corriger en premier** si le relief grandit |
| Végétation | `TierLevel = {7,6,5,8,7}` en niveaux absolus, 6 000 candidats au plus par cellule | cellules de 600 m, densité écrasée : niveaux à calculer d'après le rayon (+5) |
| Horizon | 6 fois plus loin | bien plus de terrain et d'arbres dessinés, sur un budget déjà dépassé |
| Matériau du sol | `PlanetRadius` vaut 300 000 et **n'est jamais réglé par le C++** | altitude fausse : strates, fond marin, neige au rivage |
| Matériaux, précision | `P = position locale + ChunkCenter` en flottant ; textures tous les 1,5 m ; hachage `frac(sin())` (sol, écume, strates) | pas de 1 cm : textures en escalier de près, hachage qui dégénère en motifs |
| Atmosphère | `SinkAtmosphereGround` part du rayon de la carte (2,99 km) | planète hors de son atmosphère |
| Nuages | couche à 350 m, tracé 25 km, motif réglé pour 3 km | à recaler, motif probablement répété |
| Océan, vagues | ondes en coordonnées planète ; C++ en double, shader en flottant | écart de phase négligeable pour la houle, sensible pour les rides de 12 cm (T174) |
| Recentrage | rotation au-delà de 0,6° (31 m aujourd'hui, 1 050 m à 100 km) | plus rare ; vérifier la dérive verticale, la physique et le saut de la végétation |
| Trajets | avion 216 km/h (324 en poussée) | demi-tour de planète : 1 h à 1 h 30 |
| Orbite | caméra à 2,5 rayons ; espace à 600 m, apesanteur à 800 m, engins bloqués à 1 200 m | altitudes à revoir avec le relief |
| Tests | rayon 300 000 écrit dans `PlanetShapeTests` et autres | à paramétrer |

Ce qui tient sans changement : clés du quadtree (`int32`, `uint8`), positions en double (LWC), instances et traces
relatives à leur cellule, climat et parts de biomes (fonctions de la direction), génération des véhicules près du joueur.

## Étapes (chacune vérifiable)

0. **Référence à 3 km** : test qui fige les hauteurs, poids et biomes d'un jeu de directions ; mesures de départ
   (images/s, tuiles, instances, mémoire, temps de `BuildNow`). *Vérifié quand le test passe et les chiffres sont notés.*
1. **Falaises et collision** : distance de découpe prise à la hauteur réelle de la tuile (test d'abord, fonction pure dans
   `PlanetDetail`). *Vérifié : à 3 km, debout sur le plus haut sommet, sol au niveau le plus fin.*
2. **Forme en mètres** (réalisée) : deux facteurs, `Scale = rayon / 3 km` et `Rise = hauteur des montagnes / 200 m`,
   tous deux exactement 1 à 3 km, où la forme est donc identique au bit près (essai de référence). Ce qui a une
   taille propre (collines, rivières, lacs, marais, falaises, herbe, détail du sol) multiplie sa fréquence par
   `Scale` : mêmes dimensions en mètres, donc plus nombreux sur une grande planète. Les montagnes sont aussi larges
   que hautes (fréquence `Scale / Rise`). Les continents, ceintures de montagnes, plateaux, sillons et zones
   climatiques restent proportionnels à la planète ; le continent gagne une octave à chaque doublement du rayon pour
   garder des côtes déchiquetées. Les seuils d'altitude des biomes (forêt de montagne, hauts plateaux) et le plateau
   suivent `Rise`. Volcans : quatre à 3 km, puis autant par kilomètre carré (plafond ramené de 400 à 120 par T231),
   aussi grands que des montagnes. *Vérifié par les essais `Planet.Scale.*` à 3, 30 et 100 km : parts d'eau, de
   neige, de falaises, de rivières et pente moyenne dans les mêmes bornes.*
3. **Précision des matériaux** : `PlanetRadius` réglé par le C++ ; hachage entier ; `ChunkCenter` transmis découpé
   (reste modulo la période des textures, en plus de la valeur entière). *Vérifié : captures du sol à 1,5 m aux antipodes,
   à côté des mêmes à 3 km.*
4. **Quadtree** (réalisé, `docs/preuves/T178.md`) : `MaxLevel` déduit du rayon (maille d'au plus 2,4 m : 6, 10 et 11 à 3, 30 et 100 km) ; `RootLevel` 4 essayé, sans gain, reste à 3. *Mesuré : tuiles vivantes
   (budget 700), temps de `BuildNow`, à-coups d'envoi (budget 2 ms).*
5. **Végétation** : niveaux des strates déduits du rayon. *Mesuré : instances (budget 60 000), densité par hectare égale à
   celle de 3 km.*
6. **Carte, atmosphère, nuages** : position et rayon de l'atmosphère posés au lancement d'après `Radius` ; `build_map.py`
   relancé. *Vérifié : captures au sol, à 1 km, en orbite ; lever de soleil.*
7. **Eau** : houle, courant, écume et bords des tuiles de mer aux antipodes et aux pôles. *Vérifié : nage et bateau sans
   décalage entre surface vue et surface calculée.*
8. **Recentrage et déplacements** : 10 km à pied et en voiture, 100 km en avion, rentrée depuis l'orbite (avec T112).
   *Mesuré : à-coup au recentrage, dérive de la verticale, véhicules garés retrouvés.*
9. **Trajets** : vitesses et moyens rapides selon les décisions ci-dessous.
10. **Bilan** : G20 (surface par biome), images/s au sol en forêt, sur la côte et en vol, mémoire après 30 minutes
    (budget 12 Go), temps de démarrage.

Historique : les étapes 1 à 3 ont été faites à 3 km, le rayon a changé à partir de l'étape 4.

## Critères d'acceptation
- Étant donné le rayon 100 km, quand on se place n'importe où à terre, alors le sol a une maille d'au plus 2,4 m et une
  collision.
- Étant donné `k = 1`, alors la forme est identique à celle d'aujourd'hui.
- Étant donné le rayon 100 km, alors les tests de forme (bornes, eau, neige, rivières, falaises, départ à terre) passent.
- Étant donné une course de 10 km, alors ni trou, ni tremblement visible, ni à-coup de plus de 50 ms.

## Tests
Automatiques : forme aux deux rayons, découpe et niveaux (fonctions pures). En jeu : les vérifications des étapes.

## Décisions du titulaire (2026-12-14)
- **Relief** (R84) : tout est paramétrique. Rayon, hauteur maximale, profondeur maximale et épaisseur de l'atmosphère se
  choisissent ; le relief en découle en mètres réels. Conséquence : les formes du terrain sont définies par leur taille
  en mètres (montagne, colline, rivière, falaise) et leur nombre suit la surface. Aucune constante liée aux 3 km ni aux
  hauteurs actuelles ne reste dans la forme, les matériaux ou la carte. Les essais passent à plusieurs jeux de
  paramètres. L'étape 2 ci-dessous est à réécrire dans ce sens (le facteur `k` ne suffit pas).
- **Trajets** (R85) : un voyage rapide est voulu, en vue de visiter l'univers.
- **Images par seconde** (R87) : elles sont sacrifiées avant la distance d’affichage et la qualité.

## Propositions retenues faute d'avis contraire (2026-12-17)
- Montagnes de 1,5 km et abysses de 300 m à 100 km de rayon ; 600 m et 200 m au rayon d'essai de 30 km.
- Autres corps inchangés (règle des 1 %).

## Décisions qui restent au titulaire
1. **Valeurs de départ** : montagnes et abysses à 100 km (proposé : 1 à 2 km, quelques centaines de mètres).
2. **Cascades** : une à moins de 1 km du départ (proposé).
3. **Règle des 1 %** (R58) : 100 km de rayon fait une « Terre » à 1,6 %. Les autres corps restent-ils à 1 % ?

## Hors périmètre
Lune et système solaire, secteurs de galaxie, autre bruit (T113).

## Brume sur un monde rond
La brume du moteur est plate. Dans la couche (moins de 50 m au-dessus du sol) elle couvre aussi le ciel ; au-dessus, elle s'arrête
à l'horizon réel, racine de (2 × rayon × hauteur), et s'efface entre 150 et 300 m d'altitude.
