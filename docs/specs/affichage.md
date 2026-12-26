# Spec : affichage en jeu

Critères : E1, E6 · Tâche : T036

## But
Le joueur lit d'un coup d'œil ce qui compte à cet instant, et rien d'autre. L'image reste libre.

## Règles
- **En bas à gauche** : la vitesse en grand (km/h, puis km/s à partir de 3 600 km/h) et la hauteur au-dessus de la mer en dessous (m, puis km à
  partir de 10 km). Sous l'eau à plus d'un mètre : la profondeur. À la surface : la hauteur de l'eau. En vol et en rentrée : « monte » ou
  « descend » au-delà de 1,5 m/s. Entre les mondes : l'astre de référence.
- **Corps désarticulé** : la vitesse est celle du bassin, la capsule n'en a pas.
- **Air** : visible tête sous l'eau ou tant que le souffle n'est pas plein, orange sous 25 %. Le souffle se recharge en véhicule et en
  scaphandre ; un corps désarticulé sous l'eau continue de le perdre.
- **Propulsion** : part de la poussée du scaphandre utilisée, visible quand elle sert.
- Les deux jauges restent 1,5 s après usage puis s'effacent.
- **En bas au centre** : une seule action, la touche dans un cadre puis le verbe.
- **Aide, en haut à droite** : 14 s la première fois dans une situation (à pied, eau, route, air, espace), 6 s la deuxième, puis plus jamais
  seule. Manette, joystick et clavier comptent à part. Le temps ne s'écoule pas pendant que le menu est ouvert. H (croix haut) la garde ou la retire.
- Touches et boutons suivent l'appareil utilisé en dernier et les réglages du joueur. « Stick gauche » est le mouvement, « Clic stick
  gauche » l'appui.
- Contour sombre sur le grand chiffre, ombre franche sur les petits textes : un contour y boucherait les points et les accents.

## Critères d'acceptation
- Étant donné le menu ouvert depuis longtemps, quand le joueur le ferme, alors l'aide s'affiche encore 14 s.
- Étant donné un plongeur presque sans air, quand il passe en scaphandre, alors sa jauge remonte puis disparaît.
- Étant donné un joueur au clavier, quand il appuie sur un bouton de la manette, alors l'aide et l'action montrent les boutons.

## Tests
Automatiques : `UnrealMCPTest.Hud.Figures`, `UnrealMCPTest.Hud.Fade` et les essais d'actions. En jeu : `sh Scripts/agent/ui_look.sh` (menu, à
pied, course, hélicoptère, voiture, nage, plongée, orbite, rentrée) et `sh Scripts/agent/ui_pad.sh` (manette, puis clavier).

## Hors périmètre
Carte, boussole, inventaire, réserve de carburant (la poussée du scaphandre n'est pas limitée).
