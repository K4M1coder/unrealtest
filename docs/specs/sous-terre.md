# Milieu souterrain (T255 à T257, R120 à R122)

## Pourquoi
La pluie, la lumière et l'exposition décidaient chacune de leur côté, avec les règles du dehors : il pleuvait dans les grottes et on y voyait comme en
plein jour. Le vent et les sons avaient le même défaut.

## Principe
Une seule description du lieu où se trouve la caméra, calculée une fois par image et lue par tous les systèmes. Ce n'est pas une simulation : pas de
volumes d'air ni d'eau qui circule dans la roche. Quelques valeurs suffisent, et elles se testent sans lancer le jeu.

| Valeur | Vient de |
|---|---|
| jour restant (0 à 1) | distance à l'entrée |
| épaisseur de roche au-dessus | hauteur du sol moins hauteur du point |
| humidité | épaisseur de roche, eau que porte la surface, météo récente avec retard |
| température | celle du climat, dehors comme dedans : le jeu ne la fait pas varier dans la journée |
| vent | celui du dehors à l'entrée, nul en profondeur |

| Système | Dehors | Sous terre |
|---|---|---|
| pluie, neige, feuilles | tombent jusqu'au premier obstacle | aucune ; gouttes isolées aux stalactites selon l'humidité |
| lumière | ciel et soleil | jour par l'entrée, puis lueurs vivantes proches |
| exposition | s'ouvre en sous-bois de jour | reste à la limite sombre |
| roche | mouillée par la pluie | luisante selon l'humidité, sèche en pays sec |
| vent, cheveux, vêtements, sons | selon la météo | s'éteignent avec la distance à l'entrée |

## Règles de l'humidité
- Sous peu de roche, elle suit la surface et la météo ; en profondeur, elle varie peu.
- Une averse n'agit qu'après un délai, puis la grotte sèche lentement. S'il gèle dehors, rien ne s'infiltre.
- L'eau ne coule que dans une grotte qui a une rivière ou une cascade souterraine (T257).

## Dans le code
`PlanetUnderground` (fonctions pures), `UPlanetSitesComponent::GetAround` (valeurs au point de vue, une fois par image), `build_cave.py` (la même somme
d'humidité dans la matière). Tout nouveau système qui dépend du dehors lit `GetAround`. Réglages : `planet.CaveSoak`, `planet.CaveDay`, `planet.CaveGlow`.

## Critères d'acceptation
- Étant donné une averse, quand le joueur est sous la roche, alors aucune goutte de pluie n'y tombe.
- Étant donné deux grottes, l'une sous un marais, l'autre sous un désert, alors la première luit et la seconde est sèche.
- Étant donné une averse qui commence, alors l'humidité monte après un délai, plus vite sous une roche mince.
- Étant donné le fond d'une grotte, alors le vent du dehors ne s'y entend pas et ne fait pas bouger les cheveux.

## Hors périmètre
Circulation de l'air, nappes d'eau simulées, inondation des grottes.
