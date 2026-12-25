# Spec : déplacements

Demandes : R6, R7, R14 · Critères : C3, C4, C5, C7, C8, C9, C10, E1 · Tâches : T012 à T018, T021 à T023, T044

## But
Se déplacer vite et sans rupture : courir, glisser, rebondir, grimper, nager, plonger, flotter en apesanteur.

## Règles
- **Glissade** : à partir de 420 cm/s au sol, touche s'accroupir. La pente accélère ou freine ; la direction se
  corrige (60°/s) sans gagner de vitesse ; vitesse maximale 2200 cm/s ; fin sous 250 cm/s.
- **Slide-hop** : sauter pendant la glissade conserve l'élan horizontal.
- **Rebond mural** : en l'air, nouvel appui sur saut contre une paroi abordée à plus de 200 cm/s :
  renvoi d'au moins 450 cm/s à l'opposé et de 520 cm/s vers le haut. Le corps fait demi-tour en 0,25 s et garde ce cap jusqu'au sol,
  puis revient vers la vue (540°/s).
- **Escalade** : saut maintenu contre une paroi de plus de 52° ; s'accroupir pour lâcher ; rétablissement au sommet. 150 cm/s. Une main part avec le
  pied opposé, vers la meilleure prise que des rayons trouvent ; les deux autres membres tiennent (`PlanetHolds`).
- **Franchissement** (T309) : sauter devant un obstacle le franchit, quel qu'il soit (rocher, mur, tronc). De 50 à 130 cm et mince : haie, ou saut
  d'obstacle s'il n'y a pas de sol derrière. Épais : rétablissement jusqu'à 150 cm, traction jusqu'à 270 cm, s'il y a la place de tenir debout. Au-delà,
  escalade, qui se termine par la même traction ; saut tenu en l'air, une arête à portée se rattrape. En course, l'élan est gardé. La planète ne se
  recentre pas pendant le geste.
- **Surface** : flotte les pieds à 100 cm sous l'eau.
- **Plongée** : s'accroupir, ou avancer en regardant vers le bas. Sous l'eau, déplacement en 3D
  (saut monte, s'accroupir descend). Souffle 30 s, remontée forcée à zéro, retour en 6 s à la surface.
- **EVA** : au-dessus de 600 m. Apesanteur au-delà de 800 m, gravité progressive entre les deux. Propulsion
  6 axes avec inertie (600 cm/s², ×3 avec course). En retombant, saut maintenu freine à 600 cm/s jusqu'au sol.

## Critères d'acceptation
- Étant donné une glissade en descente, quand le temps passe, alors la vitesse augmente.
- Étant donné une glissade à plat avec une direction latérale, alors la vitesse est inchangée et le cap tourne.
- Étant donné un muret de 1 m et du sol derrière, quand on saute devant, alors on passe par-dessus la main sur l'arête.
- Étant donné une paroi irrégulière, quand on grimpe, alors chaque main et chaque pied touche la roche et n'y glisse pas.
- Étant donné un appui sur un mur, alors les hanches sont à moins de 30° du nouveau cap jusqu'au sol.
- Étant donné le haut d'un mur, quand on continue de grimper, alors on finit debout au sommet.
- Étant donné un rebond, alors la vitesse s'éloigne de la paroi et monte.
- Étant donné le joueur sans air, alors il remonte.
- Étant donné une altitude de 900 m, alors la gravité est nulle ; à 500 m elle est totale.

## Tests
Règles pures : `Tests/PlanetMovesTests.cpp`. Enchaînements : PIE avec entrées simulées (`PlanetInput`).

## Hors périmètre
Tyroliennes, tap-strafe, combat.

## Parachute (R152, D203, T306)

- La touche d'usage (E, Y à la manette) ouvre la voile en l'air et la range, autant de fois que l'on veut, même en pleine chute.
  Près d'un engin sans voile ouverte, la même touche garde son sens : monter à bord.
- Refusée au sol, à moins de 8 m de haut et là où l'air ne remplit pas une voile (moins de 4 % de la densité au sol).
- Voile rectangulaire de 23 m² : 9,5 m/s en avant pour 4,8 m/s de descente, mains levées. Vers l'avant elle plonge, vers l'arrière elle freine ; gauche et
  droite tournent et inclinent. Tirer les freins d'un coup près du sol arrête la descente un instant : c'est l'arrondi.
- L'ouverture prend quelques secondes et tire au plus 4,5 fois le poids. Le vent porte la voile ; la gravité et l'air sont ceux du monde visité.
- Au sol, la voile s'affaisse sous le vent, puis disparaît dans son sac. Toute autre action (se téléporter, monter à bord, perdre connaissance) la range.
- Règles pures dans `PlanetParachute` (essai `Parachute`) ; film : `sh Scripts/agent/chute_look.sh`.
