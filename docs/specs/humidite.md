# Spec : eau et neige sur tout ce qui est exposé

Demandes : R49 · Critères : G15 à G18 · Tâches : voir `tracking.json`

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
| noyé | sous l’eau | sous la surface, quel que soit le reste |

- La pluie mouille ; la neige se dépose quand il fait 1 °C ou moins, fond au-dessus et mouille en fondant.
- Le séchage accélère avec la chaleur, le soleil et le vent.
- Chaque matière réagit à sa façon : le sol boit lentement et sèche lentement ; le feuillage retient peu ;
  le tissu s’imbibe vite ; le dur (roche, carrosserie) ruisselle et sèche vite.
- Le sol a un fond propre au lieu (désert desséché, marais détrempé, berge humide). Les objets reviennent à sec.
- Sur une personne ou un animal, l’eau où il patauge mouille jusqu’à la ligne d’eau seulement.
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

La même règle sert à la surface vue d’en haut et à la vue sous l’eau. Testé : la visibilité de chaque lieu.

## Critères d’acceptation
- Étant donné une averse, quand elle dure trois minutes, alors le sol passe de sec à trempé ou plus.
- Étant donné un vêtement trempé, quand le soleil chauffe, alors il repasse par chaque état jusqu’à sec.
- Étant donné de la neige à -5 °C, quand elle tombe, alors le sol et les dessus blanchissent ; à +8 °C elle fond
  et laisse du mouillé.
- Étant donné un personnage qui traverse un gué, alors seules ses jambes sont mouillées.

## Tests
Automatiques : états, mouillage, séchage, neige, fond par biome. En jeu : captures par état sur le sol, la
végétation, le personnage et un véhicule ; mesure du coût.

## Hors périmètre
Simulation de ruissellement, traces d’eau laissées au sol par les pieds, gel des surfaces.
Effet sur la maniabilité (glissance, boue qui freine) : à traiter après le visuel.
