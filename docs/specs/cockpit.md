# Cockpit du vaisseau

Demandes D170 et D172, exigence R126. Critères D16 (vue et commandes) et E20 (hologramme). Tâches T269, T270, T271.

## Ce que le joueur voit
1. **Vue du pilote** : la touche de vue place la caméra aux yeux du pilote. La cabine ne glisse pas quand le vaisseau tourne ; seule la tête bouge.
2. **Hologramme** : au-dessus du tableau de bord, une maquette du monde autour du vaisseau, en vraie 3D, fixée à la cabine.
3. **Commandes** : manche à droite, manette des gaz à gauche, palonnier, six boutons sur un pupitre incliné, à portée de main. Tout bouge avec ce que fait le vaisseau.

## Hologramme
| Où | Près du sol | Entre les mondes |
|---|---|---|
| Centre | Relief réel autour du vaisseau en fil lumineux, eau d'une autre teinte ; il reste de niveau avec la planète, donc il montre l'assiette | Disque gradué, astres à leur vraie direction, distance en échelle logarithmique, tige jusqu'au disque |
| Vaisseau | Miniature au centre, à sa vraie hauteur au-dessus du relief | Miniature au centre |
| Chemin | Points des 60 prochaines secondes à vitesse et virage constants | Ligne vers l'astre visé |
| À gauche | Vitesse, barre de puissance | idem |
| À droite | Hauteur, vitesse verticale | Astre visé, distance |

Règles tirées de l'étude (R132) : portée de 1, 2 ou 5 × 10ᵏ m, écrite ; 64 symboles au plus ; jamais la couleur seule ; le centre du regard reste libre.
La luminosité suit l'exposition de l'image, pour rester lisible de jour comme de nuit. L'affichage plat (vitesse, hauteur) disparaît quand l'hologramme est allumé.

## Boutons
| Bouton | Action | Touche équivalente |
|---|---|---|
| VOL | VTOL ou six axes | mode |
| CAP | pilote automatique vers l'astre devant le nez du vaisseau (le regard est sur le bouton) | cap |
| PHARES | allume, éteint | aucune |
| HOLO | hologramme | aucune |
| PORTÉE | échelle de la maquette | aucune |
| SORTIE | ouvre la verrière, descend | utiliser |

Bouton droit de la souris pour regarder librement, bouton gauche pour presser ce que l'on vise. La touche équivalente enfonce aussi le bouton : la main y va.

## Domaine et coût
- `PlanetCockpit` : règles pures (places, visée, enfoncement, échelles, chemin), essais `UnrealMCPTest.Craft.Cockpit*`.
- `UPlanetCockpitView` : pièces et hologramme ; ne travaille que dans la vue du pilote.
- Relief lu hors du fil principal, 65 × 65 points, relu avant que son bord ne se voie ; grossi 2 ou 5 fois en plaine, et c'est écrit ; budget 0,3 ms de carte graphique, 0,2 ms de processeur. À mesurer.

## Vérification
Images de jour, de nuit, en virage et entre les mondes : `sh Scripts/agent/cockpit_look.sh`.

## Hors de cette version
Presser les boutons à la manette de jeu ; cockpit de l'avion, de l'hélicoptère et du sous-marin.
