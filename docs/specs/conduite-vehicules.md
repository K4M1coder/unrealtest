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

## Le vaisseau dans l'eau (R142, T291)

- Les deux façons de voler traversent la surface : le plancher du vol est le fond, plus la mer. Aucun mode à choisir, aucune coupure.
- **Traînée** : 7,5e-4 v² par cm (coque de 30 t, 15 m² de front, Cx 0,3), selon la part de la coque immergée. Trente nœuds environ à plein régime,
  quarante avec la postcombustion. Une arrivée rapide se freine en quelques longueurs, calcul exact quelle que soit la durée de l'image.
- **Flottaison** : commandes lâchées près de la surface, il se pose à 1,1 m de tirant d'eau et suit la houle. Plus bas, il tient sa profondeur.
- **Limite** : 300 m, écrite à l'écran ; au-delà il remonte.
- Gerbe au passage selon la vitesse, bulles aux tuyères, flammes raccourcies, phares allumés d'eux-mêmes sous l'eau et éteints dehors s'ils ne l'étaient pas.
- Quitté sous l'eau, il y reste, comme le sous-marin ; quitté en surface, il flotte.
- Essai `UnrealMCPTest.Handling.Water` ; film et mesures : `sh Scripts/agent/ship_sea_look.sh`.

## Monter et descendre (R145, T060)

La touche d'action envoie le personnage à pied jusqu'à la place du pilote, en contournant l'engin (`PlanetRider::Route`) ; la portière s'ouvre à son approche.
Un geste du joueur sur les commandes annule la marche. Bloqué, ou après 7 s, il monte d'où il est.

| Engin | Passage |
|---|---|
| Vélo, moto | par la gauche ; mains au guidon, la jambe droite passe par-dessus la selle |
| Voiture, hélicoptère, avion | une main sur le montant, la tête baissée, un pied puis l'autre |
| Bateau, vaisseau | par-dessus le bord |

Un pied reste au sol pendant que l'autre bouge. Descendre est le même chemin à l'envers. En vol, en marche, à flot ou sans sol à côté, il n'y a pas
de marche possible : le corps est porté d'un point à l'autre, comme avant (`FGlide`).

## Passages de vue (C12, T286)

Tout changement de vue passe par un seul endroit, `UPlanetSmoothView`, dernier modificateur de la caméra du joueur. Il repère un changement de corps suivi
ou un saut de la vue, et mène l'œil de l'ancienne place à la nouvelle, mesurées depuis le corps : la vitesse de l'engin ne compte pas.

- Durées : 0,5 s d'ordinaire, 0,6 s pour se relever, 2,2 s vers ou depuis l'orbite. Entrer dans la cabine ou en sortir est une coupe franche : un trajet traverserait la coque.
- Une image longue n'avance le passage que de 1/40 s.
- Quand le monde tourne sous le joueur (`Recenter`), la mémoire de la vue tourne avec lui.
- Contrôle : `sh Scripts/agent/view_look.sh` relève l'œil image par image pour chaque passage.

## Caméra (R116, T243)

La caméra traîne derrière l'engin selon sa vitesse. Ce retard est borné en douceur : une longueur de bras vers l'arrière, 25 % vers l'avant,
18 % de côté, 15 % en hauteur. L'engin reste donc dans l'image à toute vitesse et dans toute direction
(`APlanetCraft::Framed`, essai `Handling.CameraFramed`, relevé en jeu `sh Scripts/agent/climb_look.sh`).

## Acceptation (banc en jeu : `sh Scripts/agent/drive_bench.sh`)

Mesuré engin par engin : vitesse atteinte, temps pour l'atteindre, distance d'arrêt, rayon de virage, marche arrière, et le propre de
chacun (angle de penché, déjaugeage, dérive, profondeur tenue, retour en stationnaire, boucle, bascule des nacelles). Chaque valeur a
sa fourchette dans le script ; une valeur dehors fait échouer le banc. Les pièces doivent avoir bougé de l'angle attendu.
