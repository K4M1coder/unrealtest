# Objets en main : hache, feu, lampe, arc, canne à pêche

Demandes D185 à D198 (R146, R147), critères C17 et C18, tâches T295 à T299. Code : `PlanetGear` (règles et gestes, sans moteur, essayés),
`PlanetGearView` (`UPlanetGearComponent` : mains, monde, lumière), `PlanetSwimPose` (couche d'animation), `build_gear.py` (modèles et flamme).

## Commandes

| Action | Clavier | Manette Xbox |
|---|---|---|
| Objet suivant : hache, arc, canne, mains libres | B | Croix droite |
| Se servir de l'objet | Clic gauche | RT |
| Feu de camp : allumer, remettre une bûche | F | X |
| Lampe torche | L | LB |
| Ramasser le gibier | E | Y |

La croix droite reste le cap dans le vaisseau, LB le roulis, X son mode : à pied ces actions n'existent pas.

## Gestes

- Une pose de bras est donnée depuis le milieu des épaules : deux mains, deux coudes, l'axe de ce que tient chaque main et le côté où pointent
  les doigts. La couche d'animation plie les bras, oriente la main d'après ses propres os (index, auriculaire, majeur) et referme les doigts :
  aucun axe d'os n'est supposé, un autre squelette au même nommage convient.
- Au repos, seuls les doigts sont tenus : les bras balancent avec la marche. L'objet est placé dans la main visible après l'animation.
- Chaque changement de geste part de la pose montrée et dure 0,22 s.
- Pendant un geste, le corps se tourne vers le regard ; c'est le CharacterMovementComponent qui tourne, il n'y a pas de second déplacement.
  L'état « viser » du personnage est mis en même temps : ses animations tournent alors les pieds. Tant qu'ils ne l'ont pas fait, le buste et les
  bras ne s'écartent pas de plus de 80° des hanches.

## Règles

- **Hache** : l'impact arrive 0,46 s après le clic. Il faut 3 à 16 coups selon l'épaisseur du tronc ; les coups se cumulent avec ceux des
  véhicules (même réserve d'énergie, `Hurt`). L'arbre tombe à l'opposé du joueur. Un tronc couché se débite en bûches, deux fois plus vite.
- **Feu** : trois bûches, 110 s chacune ; sol presque plat, hors de l'eau, de l'air pour brûler. Une forte pluie l'éteint en moins d'une minute.
- **Lampe** : dans la main gauche quand elle est libre, sinon accrochée à la poitrine. Le faisceau suit le regard.
  Le feu et la lampe sont ramenés à 2 % sous le soleil, comme les phares des engins : la lumière du jour de ce monde est mille fois plus faible
  que la vraie, celle des lampes ne l'est pas.
- **Arc** : 0,85 s pour bander ; sous un tiers la flèche ne part pas. 52 m/s à pleine tension, avec la pesanteur et l'air du monde où l'on est.
  La flèche passe par ce que montre
  le viseur jusqu'à 45 m ; au-delà, c'est au joueur de viser plus haut. Elle touche le corps dessiné de l'animal ; il en faut 1 à 8 selon sa taille. Le groupe touché s'enfuit, en suivant sa route plus vite.
- **Canne** : le bouchon va où l'on regarde (4,5 à 32 m), dans au moins 25 cm d'eau. Une touche vient en 5 à 18 s, il faut ferrer en 1,8 s, puis ramener sans dépasser la
  tension. L'espèce est tirée parmi celles que la mer du lieu peut porter ; en eau douce, une truite (maillage de morue réduit).

## Limites connues

- Les animaux ne chargent pas et le gibier reste entier : ni combat, ni dépeçage, ni inventaire (hors périmètre du cahier).
- En fuite, la cadence des pattes ne s'accélère pas encore : elle est dans la matière de l'espèce.
- Pas de son propre à ces gestes.
