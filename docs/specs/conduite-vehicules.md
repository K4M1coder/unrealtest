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
| Hybride | coussin d'air glissant, vol stationnaire, vol rapide, espace | coussin, stationnaire, croisière, spatial | nacelles basculantes, soufflantes, train rentrant, manches, verrière |

Contre les arbres et les obstacles solides : `contact-vegetation.md`.

Touche **Mode** (F) : hybride, décollage et pose ; tous les autres, projecteur.

## Caméra (R116, T243)

La caméra traîne derrière l'engin selon sa vitesse, sans limite vers l'arrière ; vers l'avant, le côté et la hauteur, le retard est borné
en douceur à 25, 18 et 15 % de la longueur du bras. L'engin reste donc dans l'image à toute vitesse et dans toute direction
(`APlanetCraft::Framed`, essai `Handling.CameraFramed`, relevé en jeu `sh Scripts/agent/climb_look.sh`).

## Acceptation (banc en jeu : `sh Scripts/agent/drive_bench.sh`)

Mesuré engin par engin : vitesse atteinte, temps pour l'atteindre, distance d'arrêt, rayon de virage, marche arrière, et le propre de
chacun (angle de penché, déjaugeage, dérive, profondeur tenue, retour en stationnaire, boucle, bascule des nacelles). Chaque valeur a
sa fourchette dans le script ; une valeur dehors fait échouer le banc. Les pièces doivent avoir bougé de l'angle attendu.
