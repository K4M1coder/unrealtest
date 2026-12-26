# Spec : niveaux de détail, de l'orbite au grain de sable

Demandes : R18 · Critères : A8, B10, E4, E8 · Tâches : voir `tasks.py list`

## But
Passer de la planète entière au grain de sable mouillé par les vagues, ou au brin d'herbe couché par le vent
sur une colline au fond d'une vallée enneigée, sans chargement : ne calculer que ce qui se voit ou se touche,
et se débarrasser du reste avant que la mémoire ou les images par seconde n'en souffrent.

Inspiration demandée : un plugin de scènes de système solaire. Il n'est pas dans le projet et n'a pas été
identifié (le plus proche trouvé : WorldScape) ; cette spec suit les techniques courantes de terrain planétaire.

## Transitions sans couture (R158, T318 à T321)

### Le sol et la mer : faits (T319)

Chaque sommet porte deux aspects : le sien et celui du carré plus grossier dont il est issu (hauteur, lumière, matières, teinte ; pour la mer : fond, pente,
rouleaux, trouble, ouverture au large). Un seul nombre par carré, le **fondu**, passe de l'un à l'autre sur la carte graphique, sommet par sommet (`UPlanetGroundMesh`,
donnée 9 de la primitive, lue par `build_terrain.py` et `build_materials.py`).

- **La distance commande, pas le temps** (`FPlanetBlend`) : à 97 % de la distance de découpe et au-delà, le carré est l'image exacte du grossier ; à 70 %, il est lui-même.
  Rien ne change quand on ne bouge pas.
- **Un échange n'a lieu qu'entre deux images identiques** : un carré se découpe quand ses enfants partent du fondu à 1, et se referme quand ils y sont revenus. Une seule finesse à la fois.
- Un carré arrivé en retard rattrape sa distance en une seconde au plus (`MostPerSecond`).
- Là où le carré grossier était sous l'eau, le carré fin garde une nappe d'eau, même si son propre sol est sec.
- La collision reste celle du sol fin : le fondu ne touche que l'image, à plus de 150 m.
- Le sol est dessiné par commandes gardées d'une image à l'autre ; la mer, qui va et vient, ne l'est pas.

Mesure : `sh Scripts/agent/seams_film.sh` puis `python Scripts/agent/seams_read.py`. La caméra ne bouge pas, on dit à la planète que le regard s'approche
(`SetDetailEye`) : tout ce qui change à l'image est alors un saut entre deux finesses. Chiffres : `docs/preuves/T318.md` et `T319.md`.

### Le reste : à faire

Plantes, forêts lointaines et biomes (T320) : les plantes s'arrêtent encore à une distance de coupe. Préparation d'avance (T321) : les carrés attendent leur
tour sans tenir compte du temps qui reste avant de les voir.

Pistes de l'étude « Échelle cosmique » (document technique), à mesurer avant d'adopter :

| Piste | Section | Emploi ici |
|---|---|---|
| Fondu géométrique ou tramé entre parent et enfant, bords contraints | 5.3 n° 13 | Sol : finesse fonction continue de la distance, calculée par la carte graphique |
| Opacité continue par taille à l'écran sur une demi-décade ; seuils d'aller et de retour écartés de 0,1 décade | 13.2, 19.6 | Plantes, forêts lointaines, rochers, sites |
| Destruction seulement après la fin du fondu (0,3 s au moins) | 19.6 | Tuiles et blocs de forêt |
| Préparer la couche suivante selon la vitesse de rapprochement | 5.3 n° 14, 11.4 | File des tuiles triée par temps avant d'être vues |
| Moins de détail sur ce qui défile vite | 11.3 | Vol rapide et descente : gain de temps par image |
| Vitesse bridée quand la file est trop longue, plutôt que des trous | 11.4, 12.4 | Vaisseau près d'une planète |
| Réserves d'objets préparées d'avance | 16.5, 16.7 | Supprimer les à-coups de création |

**Prévu pour les constructions** (R159, T322) : le système ne doit rien supposer de propre au sol ou aux plantes. Un même mécanisme (graine, taille à l'écran,
fondu, préparation d'avance) reçoit tout contenu qui se décrit à plusieurs échelles : une ville est une lueur et une trame depuis l'orbite, des îlots en vol,
des bâtiments puis des façades au sol. Le terrain s'aplanit et les plantes s'écartent sous elles à toutes les échelles à la fois.

Ordre : mesurer d'abord (T318), puis sol, plantes et biomes, enfin préparation d'avance. L'étude n'a rien mesuré dans Unreal : ses chiffres sont des points de départ.

## Règles

### Paliers (distance au regard)

| Palier | Distance | Géométrie | Objets | Matière et mouvement | Collision |
|---|---|---|---|---|---|
| P0 orbite | > 3 km | tuiles racines, ~23 m par sommet | aucun | couleur des biomes, océan en shader, nuages | non |
| P1 région | 700 m – 3 km | niveaux 4-5 | imposteurs de forêt | relief par normales | non |
| P2 paysage | 170 – 700 m | niveaux 5-6 | arbres, gros rochers | vent d'ensemble (rafales visibles sur les pentes) | non |
| P3 local | 65 – 170 m | niveau 6, ~2,3 m | arbustes, troncs, pierres | vent par plante | oui |
| P4 proche | 10 – 65 m | niveaux 7-8, 0,6 – 1,2 m | herbe, fleurs | herbe courbée par le vent | oui |
| P5 contact | 1,5 – 10 m | niveau 9, ~30 cm, déplacement Nanite | galets, brindilles, coquillages | herbe écartée par le joueur | oui |
| P6 grain | < 1,5 m | aucune géométrie en plus | aucun | grain dans le matériau (normales, parallaxe), sable mouillé | — |

Un grain de sable n'est jamais un objet : au-delà de P5, le détail est dans le matériau.

### Relief de près
Herbe, feuilles, sable et roche ont un relief tracé dans le matériau jusqu'à 9 m (`planet.Relief`) ; la neige, qui comble les creux, n'en a pas.

### Frontières entre matières
Deux couches du sol ne se fondent jamais en transparence : la plus haute dépasse, l'autre remplit les creux (touffes, cailloux,
plaques de neige). L'effet s'éteint entre 60 et 200 m, où son grain n'est plus visible.

### Parois vues de loin
Au-delà de 150 à 400 m, une falaise peut tenir dans une ou deux mailles. L'inclinaison du sol (lumière, roche, humidité du
rivage) vient alors de la facette, son orientation reste lissée entre sommets : ni triangles ni bandes.

### Une seule source pour chaque phénomène
- **Vagues** : la même fonction (temps, position) anime la mer et mouille le sable ; le sable sèche en quelques
  secondes après le retrait.
- **Vent** : un champ unique (direction, force, rafales) pour l'herbe, les arbres, les particules et les vagues.
- **Neige** : poids de biome existant, identique au sol et sur les sommets lointains.

### Calculer, garder, décharger
Chaque tuile ou cellule est dans un état :

1. **Affichée** : dans le palier, devant l'horizon.
2. **En cache** : générée mais cachée (derrière, hors champ, parent ou enfant d'une tuile affichée).
3. **Détruite** : composant et données libérés ; la graine suffit à la recréer à l'identique.

- **Horizon** : ce qui est sous l'horizon, relief compris, n'est ni généré ni affiché. Au sol, cela couvre la
  grande majorité de la sphère.
- **Champ de vision** : le rendu écarte déjà le hors-champ ; la génération le traite en dernier, sans le
  supprimer (on se retourne vite, et la collision doit exister tout autour).
- **Vitesse** : en vol, les paliers P4 à P6 ne sont pas générés (on ne les verrait pas).
- **Saut long** (téléportation) : tout décharger, puis régénérer à l'arrivée.

### Budgets et délestage

| Ressource | Budget |
|---|---|
| Temps par image | 16,7 ms |
| Tuiles vivantes (affichées + cache) | 700 |
| Instances de végétation | 60 000 |
| Mémoire du processus en jeu | 12 Go |
| Envoi au moteur | 2 ms par image |

Quand un budget est dépassé pendant une seconde, un facteur de détail baisse par crans ; il remonte après
cinq secondes sous 80 % du budget (pour ne pas osciller). Ordre du délestage : galets et brindilles, densité de
l'herbe, rayon des arbustes, rayon des arbres, finesse du terrain. Si la mémoire reste critique, le cache est
détruit en premier.

**Plancher du relief : 0,7** (T246). Plus bas, les chenaux se brisent en chapelet vus d'avion pour 1 à 2 ms gagnées. Au plancher, des images
lentes réduisent la définition de l'image (70 % au moins) ; trop de carrés ou de mémoire ne la réduisent jamais. Essai : `planet.Detail` fixe la finesse.

**Rien de tout ou rien peint au sommet** (T246) : une grandeur qui change de milieu en milieu (teinte, eau du sol) suit une part continue
(`FPlanetShape::GroundLook`), sinon le maillage la découpe en plaques.

**Aucun motif répété** (T252) : une texture du sol n'est jamais posée côte à côte telle quelle ; l'endroit choisit la partie de l'image. Couleur,
hauteur et normale suivent le même décalage. Une limite entre deux sols reste découpée tant qu'un pixel est plus petit que la découpe. Une couche
absente d'un endroit n'est pas lue.

**Feuilles pleines au cœur des bois** (T307) : au-delà de 30 m, une feuille ne se découpe plus au pixel si la forêt l'entoure de tous côtés et si l'œil est
sous les cimes (moins de 7 m du sol pour y entrer, 12 m pour en sortir). Jamais pour un arbre isolé, une lisière ou une vue d'avion : la carte entière pend
comme un chiffon sur le ciel. La bascule se fait un carré par image, le plus proche d'abord. Rien de cela en qualité Meilleur.
Les carrés de lisière suivent la même règle seulement quand le joueur est dans le bois (entrée à 25 m du bord, sortie à 5 m, T308).

## Critères d'acceptation
- Étant donné un joueur au sol, quand on compte les tuiles au-delà de l'horizon, alors aucune n'est affichée.
- Étant donné des images de 25 ms pendant 1 s, alors le facteur de détail baisse d'un cran.
- Étant donné des images de 12 ms pendant 5 s, alors il remonte d'un cran, jamais au-dessus de 1.
- Étant donné la mémoire au-delà du budget, alors le cache est vidé.
- Étant donné le joueur au bord de l'eau, alors le sable atteint par une vague est mouillé puis sèche.

## Roche, neige et exposition (T253)
- Tout motif plus fin qu'un pixel s'éteint : strates, taches, crêtes. Au-delà de 1,8 km, les textures passent à une copie de 47 fois leur taille.
- La neige vieille porte des crêtes orientées par le vent, par endroits ; elle ne fait ni flaque ni terre sombre.
- Sur un sol blanc, l'exposition s'ouvre de 0,4 cran et la mesure est limitée à 0,9 : une image pleine de neige reste blanche.
- De jour, à moins de 200 m du sol, la mesure peut descendre à -3,5 : aucun sous-bois noir (T046) ; à -1 seulement dès qu'un dixième de neige tient au sol, qui
  éclaire le sous-bois par-dessous (T262) ; la neige ne compte qu'au-delà d'un tiers du sol. La nuit, près du sol, elle va aussi à -3,5, et ce que le ciel
  perd en lumière (`planet.NightSky`) est rendu à l'ambiance, seule lumière sous les arbres (T264). Ailleurs elle s'arrête à -2, pour la nuit et l'espace.

## Tests
Horizon, délestage et choix du palier : fonctions pures (`PlanetDetail`), tests d'abord. Vent, vagues, grain :
en jeu, avec captures.

## État mesuré au 2026-12-12 (avant cette spec)
546 tuiles (528 affichées), jusqu'à 18 761 instances, 44 à 55 images/s en PIE éditeur. Finesse maximale du sol :
2,3 m par sommet (P3) : les paliers P4 à P6 restent à faire. Pas de vent, pas de sable mouillé.

## Hors périmètre
Simulation de grains, simulation de fluide, érosion en temps réel.
