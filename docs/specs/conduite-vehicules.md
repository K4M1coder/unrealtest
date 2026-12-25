# Conduite, modes et pièces mobiles

Demande : R100 · Critères : D14, D9, D10 · Tâche : T199 · Complète `parc-vehicules.md`

Chaque engin a son modèle de conduite (pur, testé : `PlanetHandling`, `PlanetFleet::Roll`) et ses pièces (`PlanetFleet::FTurning`).
Les pièces lisent les commandes réellement appliquées (`FControls`), jamais la touche : ce qu'on voit est ce qui agit.

| Engin | Conduite propre | Modes | Pièces mobiles |
|---|---|---|---|
| Vélo | penche dans les virages, roue libre, marche arrière à pied, pied à terre à l'arrêt | pédalage, roue libre, béquille | guidon et fourche, deux roues, pédalier (arrêté en roue libre), béquille |
| Moto | penche, cabre à pleine poussée, pique au freinage, recule au pied | roulage, cabrage, béquille | guidon et fourche, roues suspendues, béquille |
| Voiture | transfert de charge, roulis, frein à main qui fait glisser l'arrière | roulage, glisse | quatre roues suspendues, direction, volant, portière |
| Course, buggy | Chaos (Epic) : moteur, boîte, suspension ; frein à main | roulage, dérapage | roues et suspensions Chaos |
| Bateau | coque : se cabre vers 30 km/h puis déjauge ; dérape en virage, court sur son erre, gouverne par la poussée | déplacement, planage, marche arrière | moteur hors-bord orientable, hélice, volant, manette |
| Sous-marin | lourd, inerte ; remplit ou vide ses ballasts, tient sa profondeur | surface, plongée | hélice, gouvernail, barres de plongée, manches, écoutille |
| Hélicoptère | va où il penche, garde son élan quand le nez tourne, revient en stationnaire commandes lâchées | rotor à l'arrêt, stationnaire, croisière | rotor principal qui s'incline, rotor de queue, manche, pas collectif |
| Avion | tangage et roulis libres, décroche, boucle, tonneau, poussée brève | roulage au sol, vol, décrochage | hélice, roues, ailerons, volets, profondeur, direction, volants, portière |
| Hybride (vaisseau) | deux façons de voler, voir plus bas | VTOL, six axes (air et espace), cap automatique | nacelles basculantes, soufflantes, train rentrant, manches, verrière |

Contre les arbres et les obstacles solides : `contact-vegetation.md`.

Ce que chaque stick, gâchette et axe demande à chaque engin : `manette-joystick.md`.

Touche **Mode** (F, X à la manette) : vaisseau, passe du VTOL aux six axes et retour ; tous les autres, projecteur.

## Vaisseau : VTOL et six axes (R117, T244)

Lois pures : `PlanetHandling::Vtol`, `Thrust`, `Spin`, `MouseStick` ; essais `Handling.Vtol` et `Handling.SixAxes`.

| | VTOL (par défaut) | Six axes |
|---|---|---|
| Avant, arrière | Z, S / stick gauche : 80 km/h, 144 en pleine puissance ; 48 en arrière | mêmes touches ; vitesse selon la hauteur libre, double en postcombustion |
| Côtés | Q, D / stick gauche : glisse sans tourner, 55 km/h | mêmes touches, poussée latérale |
| Haut, bas | Espace, C / gâchettes : vertical du lieu | mêmes touches, vertical du vaisseau |
| Lacet | souris, stick droit : tourne sur place | souris, stick droit |
| Tangage | automatique (la souris lève le regard) | souris, stick droit : boucles comprises |
| Roulis | automatique | touches à gauche de X et X (W et X en AZERTY), LB et RB |
| Commandes lâchées | s'arrête, tient sa place et sa hauteur, d'aplomb | s'arrête et garde son attitude, quelle qu'elle soit |

- Au sol il repose sur ses jambes. Si on lui demande d'avancer, il monte d'abord à 1 m, hauteur qu'il garde en se déplaçant bas ; la
  descente ralentit près du sol (moins de 1,1 m/s au contact).
- La bascule de mode conserve la vitesse. En revenant au VTOL il se redresse à 126°/s au plus.
- Au-dessus du début de l'espace les six axes continuent, avec les vitesses de `PlanetNav` ; plus de redressement automatique près d'un monde.
  Le cap automatique vers la planète de départ rend la main en VTOL, d'aplomb ; toute commande le reprend.
- Clic droit tenu : la souris regarde autour sans piloter. Le mode est affiché devant l'altitude, l'aide a sa page par mode.
- Limites : pas de portance ni de décrochage (l'ordinateur de vol tient le vaisseau) ; pas d'inversion de l'axe vertical.

## Caméra (R116, T243)

La caméra traîne derrière l'engin selon sa vitesse. Ce retard est borné en douceur : une longueur de bras vers l'arrière, 25 % vers l'avant,
18 % de côté, 15 % en hauteur. L'engin reste donc dans l'image à toute vitesse et dans toute direction
(`APlanetCraft::Framed`, essai `Handling.CameraFramed`, relevé en jeu `sh Scripts/agent/climb_look.sh`).

## Acceptation (banc en jeu : `sh Scripts/agent/drive_bench.sh`)

Mesuré engin par engin : vitesse atteinte, temps pour l'atteindre, distance d'arrêt, rayon de virage, marche arrière, et le propre de
chacun (angle de penché, déjaugeage, dérive, profondeur tenue, retour en stationnaire, boucle, bascule des nacelles). Chaque valeur a
sa fourchette dans le script ; une valeur dehors fait échouer le banc. Les pièces doivent avoir bougé de l'angle attendu.
