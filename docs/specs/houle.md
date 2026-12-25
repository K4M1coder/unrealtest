# Spec : houle selon la profondeur et l'étendue

Demandes : R81 · Critères : A5, G7 · Tâches : T177

## But
La mer est calme dans les lacs et les rivières, agitée au large, et la plus forte au-dessus des abysses.

## Règles
- Chaque lieu a une **exposition** de 0 à 1, fonction pure de la graine : distance à la côte (approchée par le champ
  `Continent`, négatif en mer), profondeur, et nature du plan d'eau (lac, rivière, marais : près de 0).
- Les moutons suivent l'exposition, de près comme de loin : aucun sur un lac abrité.
- La hauteur des vagues croît avec l'exposition, sans jamais décroître quand on s'éloigne ou que le fond descend ; elle
  est maximale sur les abysses et les sillons, et reste sous `0,78 × profondeur`.
- Hauteur significative obtenue (T315) : 0,95 m à la côte, 3,8 m au large par temps ordinaire, 11 m au plus fort d'une tempête. Un lac garde son clapot.
- Exposition : la moitié est atteinte à 400 m de la côte (houles courtes entières), l'autre entre 400 m et 6 km, plus vite sur un fond profond (houles longues).
- Les **longueurs d'onde sont fixes** ; seules les amplitudes varient d'un lieu à l'autre (sinon la phase se déchire).
  Le large ajoute trois ondes longues (97, 150 et 230 m), absentes près des côtes : voir `mer-du-large`.
- `PlanetWaves` et le matériau gardent la même table ; `MaxHeight` suit (jupes de mer, caméra sous l'eau).

## Critères d'acceptation
- Étant donné un lac, une baie et le large, alors les hauteurs sont croissantes dans cet ordre.
- Étant donné une abysse, alors la hauteur y est au moins égale à celle de tout autre lieu, au même instant moyen.
- Étant donné une ligne de la plage au large, alors la hauteur ne saute pas entre deux sommets voisins.
- Étant donné le nageur ou le bateau au large, alors il suit la surface vue à 20 cm près et n'est pas traversé par elle.

## Tests
Automatiques, d'abord : exposition et hauteur (bornes, ordre, continuité, `MaxHeight` jamais dépassé). En jeu : mêmes
lieux vus de la surface et d'avion ; bords de tuiles ; vue de dessous (T169) ; nage et bateau.

## Ce qu'il faut ajouter
`PlanetShape::Exposure(Dir)` ; l'exposition dans le canal alpha de la couleur des sommets d'eau (aujourd'hui 1) ;
`PlanetWaves::Height` la reçoit en paramètre. Aux mailles grossières, la géométrie de la houle s'efface avec la distance.

## Dépendances
**T178** : le rayon fixe l'étendue des océans, et la profondeur des abysses (60 m aujourd'hui) est une décision de la
spec `planete-100km`. La règle et ses tests peuvent s'écrire avant ; les valeurs se règlent après. Précède T176.

## Hors périmètre
Tempêtes propres à un lieu, réfraction autour des îles.

## Question résolue
Hauteur au plus fort : le titulaire veut des vagues « beaucoup plus grandes » au large (R154). Ce qui flotte est porté par la montée de l'eau
(`PlanetWaves::FRide`), sans quoi un nageur restait des mètres sous la crête.
