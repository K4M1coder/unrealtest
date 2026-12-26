# Spec : tableaux de bord et vue du pilote

Demandes : R141 · Critère : D17 · Tâche : T290. Le vaisseau a sa propre cabine : `cockpit.md`.

## But
Depuis la place du conducteur de chaque engin (touche V), on voit l'intérieur, ses mains sur les commandes et des instruments qui disent vrai.

## Règles
- `PlanetDash` (pur) décrit chaque cabine : place, inclinaison et taille des panneaux, cadrans, arceaux, regard au repos, largeur de vue.
- `UPlanetDashView` les dessine : une image par panneau, 24 points par centimètre, refaite 20 fois par seconde et seulement quand on est à l'intérieur.
  Aucune aiguille n'est un objet : un cadran de plus est une ligne dans `PlanetDash.cpp`.
- La matière `M_Dash` est une peinture sous verre le jour, éclairée par l'arrière la nuit.

| Engin | Instruments |
|---|---|
| Vélo | compteur : vitesse, altitude, cap |
| Moto | vitesse, compte-tours ; tournent avec la fourche |
| Voiture | vitesse, compte-tours, chiffre central, charge ; console : cap, altitude, montée |
| Buggy d'Epic | vitesse, compte-tours du moteur réel ; volant et colonne ajoutés (`PlanetDash::Open`), sa carrosserie n'en a pas |
| Voiture de sport d'Epic | aucune : sa carrosserie n'a pas d'intérieur, la vue est celle du capot |
| Bateau | nœuds, cap, compte-tours, hauteur d'eau sous la coque |
| Avion | les six instruments de base, compte-tours, gaz ; doublés à droite |
| Hélicoptère | les six, tours du rotor, couple |
| Sous-marin | profondeur, cap, vitesse, montée |

- L'altitude se lit comme sur une horloge (centaines, puis milliers de mètres) ; vitesses et montées ont des graduations resserrées vers le haut,
  car un même avion vole de 60 à 1 800 km/h.
- **Boîte de vitesses** : le régime monte dans chaque rapport et retombe au changement (5 rapports en voiture, 6 à moto).
- **Deux-roues** : la tête ne suit que 35 % de l'inclinaison ; le regard au repos est plus bas pour voir le guidon.
- **Mains** : chaque main est donnée par le centre de ce qu'elle tient, le sens du pouce et celui des doigts (`FHold::Take`) ; les doigts se ferment
  dessus avec le même code que pour les outils.

## Critères d'acceptation
- Étant donné un conducteur assis, quand il passe en vue intérieure, alors le panneau principal est dans l'image sans bouger la tête, sous l'horizon.
- Étant donné un avion incliné à droite, alors l'horizon artificiel penche à gauche.
- Étant donné un engin arrêté, alors les aiguilles sont à zéro ou au ralenti.

## Essais
`UnrealMCPTest.Craft.DashPlaces`, `UnrealMCPTest.Craft.DashNeedles`, `UnrealMCPTest.Rider.*` ; images : `sh Scripts/agent/cabins_look.sh`.

## Hors périmètre
Boutons à presser hors du vaisseau ; pannes ; radio.
