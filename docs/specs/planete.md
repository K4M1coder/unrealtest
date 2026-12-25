# Spec : forme de la planète

Demandes : R2, R3, R93, R107 · Critères : B1, B2, G20, F2 · Tâches : T008, T009, T042, T045, T178, T229

## But
Des planètes et des lunes crédibles par leur taille et leur environnement, toujours identiques pour une même graine.

## Règles
- Rayon (niveau de la mer) : 100 km par défaut, réglable de 100 à 10 000 km. Les autres corps font 1 % de leur taille
  réelle (R58) ; la Lune a donc 17,4 km de rayon. Aucune planète d'essai plus petite.
- Relief déduit du rayon : sommets à 1,5 % du rayon (200 m à 8,85 km), fonds à 0,3 fois les sommets. À 100 km : 1,5 km et
  450 m.
- Collines, falaises, rivières et lacs ont une taille en mètres ; leur nombre suit la surface.
- Quatorze biomes (G9), selon le climat, l'altitude et l'eau. La neige couvre 2 à 20 % des terres.
- Lacs du relief : de toutes tailles (quelques dizaines de mètres à 2 km), groupés en régions d'une douzaine de kilomètres ;
  marais larges d'environ 2 km.
- Sable des plages réservé au littoral. Loin de la mer, les rives des lacs et des rivières sont herbeuses, avec un liseré
  de sable de quelques décimètres au plus au-dessus de l'eau.
- **Couleur de l'herbe** (T261) : fraîche, elle renvoie un quart de rouge de moins que de vert ; sèche, un peu plus. Les deux alternent en taches
  de quarante à deux cents mètres. Jamais de kaki saturé.
- Volcans : 120 au plus, à quatre cônes au moins l'un de l'autre, beaucoup de petits et peu de grands. La plupart dorment :
  la végétation y remonte et seul le sommet reste de lave nue.
- Conifères sur la roche : seulement sous 21 °C et hors des climats arides.
- Vu de loin (plus de 100 m entre deux points du maillage), chaque point montre l'aspect moyen du sol autour de lui : pas de
  mare isolée en polygone de sable, ni de halo de sable au bord des eaux intérieures dès 20 m entre deux points. Dès 450 à 900 m, le sol des
  forêts prend la couleur des cimes, sauf en savane, en marais et sur la neige installée.
- Point de départ : terre ferme, prairie, à 3 km au moins de la mer, sol dégagé sur 60 m, **de 10 à 25 °C**. Si
  rien ne convient, on renonce d'abord au sol dégagé (la forêt est alors admise), puis au climat, puis à la distance.

- **Sols des mondes sans vie** (T267) : `GroundMaterial()` choisit la variante de `M_PlanetTerrain` selon la nature de l'astre : `MI_Terrain_Volcano`
  (scories, lave), `MI_Terrain_Dry` (désert, glace, air dense : sable et roche nue), `MI_Terrain_Moon` (régolithe) pour le reste. Aucune mousse, aucun
  lichen, et de la lave seulement sur un monde volcanique.

## Critères d'acceptation
- Étant donné la même graine, quand on interroge la même direction, alors la hauteur est identique.
- Étant donné deux graines différentes, alors les reliefs diffèrent.
- Étant donné une direction quelconque, alors la hauteur reste entre les bornes et les poids entre 0 et 1.
- Étant donné un rayon de 100, 300 ou 1 000 km et trois graines, alors le départ est au sec, tempéré et entre 5 et 30 °C.
- Étant donné une hauteur négative, alors le biome est « sous l'eau ».
- Au moins 1 % des terres est trop raide pour marcher (falaises à escalader).
- Vu de loin, moins de 0,5 % des points tempérés de l'intérieur des terres sont du sable.
- Loin de la mer, moins de 10 % des rives sont sableuses.
- Les petits lacs du relief couvrent 0,3 à 10 % de l'intérieur des terres, sans compter ceux des rivières.

## Tests
`PlanetShapeTests`, `PlanetLargeTests`, `PlanetScaleTests` (17,4, 34, 100 et 300 km), `PlanetWaterLookTests` (rives), `PlanetChunkTests` (vue de loin). Aspect des biomes : en jeu.

## Voir aussi
Rivières, lacs et chutes : `cascades.md`. Autres mondes : `systeme-solaire.md`.
