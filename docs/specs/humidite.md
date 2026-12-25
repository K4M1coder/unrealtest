# Spec : eau et neige sur tout ce qui est exposé

Demandes : R49, R76 · Critères : G15 à G18 · Tâches : voir `tracking.json`

## But
La pluie, la neige et l’immersion laissent une trace visible sur le sol, la végétation, les personnes, les
animaux et les objets, puis s’en vont avec le temps.

## Règles
Une surface porte une quantité d’eau (0 à 1) et une couche de neige (0 à 1). L’eau se lit en huit états :

| État | Eau | Aspect visé |
|---|---|---|
| desséché | moins de 0,06 | teinte pâlie, mate, végétation jaunie |
| sec | 0,06 à 0,2 | aspect d’origine |
| légèrement humide | 0,2 à 0,4 | teinte un peu plus sombre |
| très humide | 0,4 à 0,6 | sombre, reflets naissants |
| mouillé | 0,6 à 0,75 | film d’eau, brillant |
| trempé | 0,75 à 0,9 | très sombre et brillant |
| détrempé | 0,9 et plus | flaques sur le plat, boue |
| noyé | sous l’eau | aucun effet : ni film, ni brillance, ni assombrissement, ni gouttes, ni neige |

- La pluie mouille ; la neige se dépose quand il fait 1 °C ou moins, fond au-dessus et mouille en fondant.
- **Chaque apport d’eau entretient un niveau** (R76). La bruine entretient moins que l’averse. Sous ce niveau la
  surface s’imbibe ; au-dessus elle sèche, en repassant par chaque état, jusqu’à ce niveau : une surface détrempée
  qui ne reçoit plus qu’une bruine redevient humide. Sans apport, le niveau est le fond du lieu.
- La règle est la même pour le sol, le relief, la végétation, les rochers, les objets, les personnes, les animaux
  et les véhicules.
- **Sous la ligne d’eau, aucun effet** : ce qui est immergé (fond, rocher, plante, personne, véhicule) garde son
  aspect d’origine, l’eau autour fait le rendu. L’eau retenue apparaît quand la partie émerge, puis sèche.
- **Sous la neige, tout finit par se couvrir**, personnage compris. Jamais de neige sous l’eau : la neige immergée
  disparaît et ne revient pas à l’émersion ; il faut qu’il neige de nouveau.
- Le séchage accélère avec la chaleur, le soleil et le vent.
- Chaque matière réagit à sa façon : le sol boit lentement et sèche lentement ; le feuillage retient peu ;
  le tissu s’imbibe vite ; le dur (roche, carrosserie) ruisselle et sèche vite.
- Le sol a un fond propre au lieu (désert desséché, marais détrempé, berge humide). Les objets reviennent à sec.
- Sur une personne ou un animal, l’eau où il patauge mouille jusqu’à la ligne d’eau seulement.
- **Neige et eau tiennent à la surface** (R157, T317) : le motif se lit sur le corps au repos, dans les axes de son porteur, jamais dans ceux du monde. Ce qui tourne (roues, manivelles, hélices) la porte sur le dessus à l'arrêt, la jette en un tour et n'en reprend qu'arrêté sous la neige (`Thrown`, testé). Contrôle : `snow_hold.sh`.
- **Le film ne se voit jamais à travers les cheveux** (R123, T259, testé) : il est dessiné avant eux, et ils restent aussi opaques qu'au sec.
  Rien de transparent derrière la tête (poussière, neige soufflée, fumée) ne les efface non plus (T263, testé) : trois réglages de `Config/DefaultEngine.ini`.
  Vu par la tranche, il s'efface : pas de liseré blanc autour du visage ni des manches.
- Tout ce qui apparaît dans le monde (véhicules, animaux, objets physiques) reçoit la règle sans code propre.

## Eau trouble (R50, G19)
La couleur et la transparence de l’eau dépendent du lieu et de l’épaisseur traversée :

| Lieu | Aspect | Visibilité visée |
|---|---|---|
| large, eau profonde | bleu sombre, limpide | plus de 20 m |
| côte et lagon | turquoise clair | 10 à 20 m |
| rivière | brun-vert, sédiments | 2 à 5 m |
| lac | vert sombre | 3 à 8 m |
| marais | vert ou brun boueux, presque opaque | moins de 1 m |

**Lumière sous l'eau** (T154) : les vagues concentrent le soleil en un réseau mouvant sur ce qui baigne dans l'eau, net d'un à quelques mètres de fond,
éteint vers 30 m ; des rayons suivent le soleil dans l'eau. Nuages et soleil rasant les effacent. De fins débris dérivent avec la mer, sous la surface, à moins
de 5 m de l'œil. Vers le haut, le ciel tient dans un disque de 48,6 degrés autour de la verticale (fenêtre de Snell, T254) ; autour, la surface reflète la mer.

La même règle sert à la surface vue d’en haut et à la vue sous l’eau. Testé : la visibilité de chaque lieu.
D'un lieu à l'autre la teinte change en continu : aucune marche, même au bord d'un marais (testé).
La teinte des marais s'arrête à la côte : au large l'eau garde sa couleur de mer (T241, testé). La lumière du soleil diffusée dans l'eau s'éteint
avec la hauteur du soleil au-dessus de l'horizon du lieu, sans compter sur l'ombre de la planète, qui finit en ligne droite.

## Marais et pays mouillé vus de haut (T246)
Le marais se fond dans le milieu voisin (`MarshShare`, testé). De 150 à 600 m, l'herbe et les cimes cachent l'eau à leur pied : le sol mouillé
reste sombre mais ne reflète plus le ciel, sauf le sable et la roche ; quelques éclats demeurent.

## Sol sec (T249)
- La berge détrempée n'existe que sur un monde qui a une mer (`FPlanetShape::GroundWater`, testé).
- Terre, sable et poussière secs ne luisent pas, même sous un soleil rasant : reflet spéculaire 0,03, contre 0,5 mouillé.
- Le sable boit l'eau : il fonce d'un seul tenant, presque sans flaque (T251).

## Critères d’acceptation
- Étant donné une averse, quand elle dure trois minutes, alors le sol passe de sec à trempé ou plus.
- Étant donné un vêtement trempé, quand le soleil chauffe, alors il repasse par chaque état jusqu’à sec.
- Étant donné de la neige à -5 °C, quand elle tombe, alors le sol et les dessus blanchissent ; à +8 °C elle fond
  et laisse du mouillé.
- Étant donné un personnage qui traverse un gué, alors seules ses jambes sont mouillées, une fois sorties de l’eau.
- Étant donné une surface détrempée sous une bruine, quand le temps passe, alors elle redescend état par état
  jusqu’au niveau de la bruine et y reste.
- Étant donné un corps enneigé qui entre dans l’eau jusqu’à la taille, alors la partie immergée n’a ni neige ni
  film, et elle ressort mouillée, sans neige.
- Étant donné le fond marin, alors il n’est ni assombri ni brillant du fait de l’humidité, et jamais enneigé.

## Tests
Automatiques : états, mouillage, séchage, neige, fond par biome. En jeu : captures par état sur le sol, la
végétation, le personnage et un véhicule ; mesure du coût.

## Hors périmètre
Simulation de ruissellement, traces d’eau laissées au sol par les pieds, gel des surfaces.
Effet sur la maniabilité (glissance, boue qui freine) : à traiter après le visuel.
