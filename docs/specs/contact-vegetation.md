# Spec : contact des véhicules avec la végétation

Demandes : R105, R112 · Critères : D15, G5 · Tâches : T213, T214, T215, T216, T240

## But
Les arbres comptent pour tout ce qui roule, vole ou flotte. Frôler des cimes ralentit et déséquilibre ; un petit arbre tombe ; un gros
tronc ou un bois trop dense détruit l'engin. On décolle et on se pose donc là où c'est dégagé.

## Règles
Un seul système, `PlanetWood` (règles pures, unités SI) appliqué par `AProceduralPlanet::UpdateDamage` à tous les véhicules.

**L'arbre** vient de l'instance posée : hauteur H du maillage à l'échelle, rayon de cime, bas de cime selon l'essence (épicéa 5 % de H,
pin 50 %, feuillus 35 %). Diamètre du tronc au pied : H / 50, nul au sommet, linéaire entre les deux (20 m : 40 cm).
Les troncs couchés et les souches ne basculent pas : ils éclatent (voir **Bois mort**).

**Le vent** agite tous les arbres debout jusqu'à 150 m (`planet.TreeWind`, 90 m en réglage Fluide), les autres plantes jusqu'à 25 m. Les rochers
et le bois mort ne bougent pas au vent.

**L'engin** est un fuselage (demi-largeur, bas, haut) et, s'il en a, des ailes ou un rotor (demi-envergure, hauteur), avec sa masse, sa
surface frontale et sa tenue : la perte de vitesse brutale qu'il supporte.

| Engin | Masse, kg | Surface, m² | Demi-envergure, m | Tenue, m/s |
|---|---|---|---|---|
| Vélo | 90 | 0,6 | — | 4 |
| Moto | 280 | 0,9 | — | 5 |
| Voiture, voitures Chaos | 1400 | 2,2 | — | 11 |
| Bateau | 900 | 3 | — | 8 |
| Avion | 1200 | 9 | 4,9 | 8 |
| Hélicoptère | 1500 | 8 | 5,2 | 5 |
| Hybride | 3000 | 9 | 2,9 | 14 |
| Sous-marin | 8000 | 6 | — | 8 |

- **Cime** : force = part de l'engin dans la cime × surface × (250 Pa + ½ × 1,2 × v²). Elle freine, et pousse l'engin du côté touché
  (lacet, l'aile de ce côté s'enfonce). Les parts s'ajoutent d'un arbre à l'autre sans dépasser l'engin entier.
- **Tronc** : le casser coûte 5·10⁶ × d³ joules, d étant le diamètre à la hauteur du choc. Si l'énergie de l'engin suffit, l'arbre tombe et
  l'engin garde le reste de sa vitesse ; sinon l'arbre tient et l'engin s'arrête. Touché dans sa moitié haute, l'arbre plie sans tomber.
- **Tronc entamé** : un choc au-delà de 3 m/s qui ne casse pas l'arbre y laisse son énergie ; le suivant part de là. Tout arbre finit donc par
  tomber (20 m : six chocs de voiture à 33 km/h). Les 256 derniers troncs entamés sont retenus.
- **Bois mort** (souche, tronc couché) : bois pourri, dix fois moins tenace, épaisseur de 10 à 60 cm tirée de la taille du maillage. Assez
  d'énergie : il éclate en deux à six morceaux et ne revient pas avec sa cellule. Sinon il tient, s'entame et arrête l'engin.
- **Usure du choc** : les pertes de vitesse s'additionnent et s'oublient en une seconde. Au-delà de la tenue de l'engin, il est détruit :
  un tronc trop gros ou un bois trop dense, c'est la même règle.
- **Obstacle solide** (gros rocher, sol, bois mort qui tient) : la vitesse perdue d'une image à l'autre au-delà de ce que font des freins
  (30 m/s²) compte dans la même usure. Percuter un gros rocher à 60 km/h détruit une voiture.
- **Arbre abattu** : il disparaît de sa cellule, bascule dans le sens du choc, reste couché, laisse une souche.
  L'engin le couche en avançant (jamais de tronc debout au travers de l'engin) et traîne son pied, au plus la moitié de sa hauteur. La planète s'en souvient
  toute la partie, même quand la cellule est refaite.
- **Écrasement** : le conducteur est jeté dehors en ragdoll, avec la vitesse de l'engin s'il est à découvert (vélo, moto), presque sans
  vitesse sinon ; jamais vers le bas ni à plus de 20 m/s, et un corps passé sous le sol y est reposé. L'engin tombe sous son poids, fume, s'immobilise. Remonter dedans une fois immobile le remet en état : on ne reste
  jamais à pied sans recours.
- **Bande dégagée** (`GetStrip`, règle `Count`) : l'avion roule 40 m puis monte de 30 cm par mètre ; un obstacle de hauteur H doit donc être à
  40 + (H + 2) / 0,3 mètres (15 m : 97 m). Hélicoptère et hybride montent droit : il leur faut leur envergure et 1,5 m, tout autour. Arbres,
  rochers de plus de 60 cm, eau et pente de plus de 30 % comptent. Rien n'est interdit : ce qui dépasse, on le touche.
- **Aide à l'écran** : près du sol et lentement seulement, à la suite de la vitesse : « piste 62 m sur 97 », « piste dégagée », ou « place
  trop étroite » pour ce qui monte droit.
- Un engin arrêté ou qui s'éloigne d'un tronc n'est ni freiné ni détruit.

## Critères d'acceptation
- Étant donné un avion à 60 m/s, quand la moitié de son envergure traverse une cime, alors il ralentit et tourne vers cette cime.
- Étant donné une voiture à 15 m/s, quand elle heurte un arbre de 6 m, alors il tombe ; un arbre de 30 m, alors elle s'écrase.
- Étant donné un avion qui frôle des cimes, alors il continue ; en plein bois dense, alors il s'écrase.
- Étant donné un arbre abattu, quand on revient après s'être éloigné, alors il n'est plus debout.

- Étant donné une voiture à 60 km/h, quand elle heurte une souche ou un tronc couché, alors il éclate et elle continue, ralentie.
- Étant donné un arbre qui tient, quand on le heurte plusieurs fois, alors il tombe.

## Tests
Règles pures : `UnrealMCPTest.Wood.*`. En jeu : `python Scripts/agent/survey.py wood`, `sh Scripts/agent/deadwood_look.sh` (bois mort, chocs
répétés), `sh Scripts/agent/tree_wind.sh` (vent).

## Hors périmètre
Dégâts partiels sur la carrosserie, incendie, arbres poussés à pied.
