# Faune : espèces et vie en groupe

Demandes R129 (vivant varié dans tous les biomes), D177. Critères G12 (mer), G13 (terre), G14 (air). Tâche T274.
État : codé et vu en jeu le 2026-12-25 (`docs/preuves/T274.md`) ; 908 animaux coûtent environ 1,5 ms par image dans la savane. Corps et matière : `PlanetFaunaModel`, `M_Fauna`. Table et mouvements : `PlanetFauna`.

## Constat

Avant T274, les 40 espèces existaient dans tous les biomes, mais chaque animal tourne en rond autour du centre de son groupe
(`MemberOffset`), chacun dans son sens. Rien ne ressemble à un troupeau, à un banc ou à une nuée. Un groupe montre au plus 40 animaux.

## Règles

1. La place d'un animal reste une fonction de la graine, de son groupe, de son numéro et du temps. Aucun état, même monde pour tous.
2. Chaque espèce a une manière de vivre (`EBand`) :

| Manière | Mouvement | Exemples |
|---|---|---|
| Solitaire | suit seul un long chemin sinueux | tigre, baudroie, chouette |
| Troupeau | tous suivent le même chemin et regardent dans le même sens ; places irrégulières, chacun flâne un peu | cerfs, éléphants, rennes, zèbres |
| Banc | volume serré qui se tord et se resserre, animaux parallèles, virage qui se propage de la tête à la queue | sardines, thons, poissons de récif |
| Nuée | volume changeant, grandes courbes rapides | étourneaux, pétrels |
| Vol en V | deux files derrière un meneur | oies, grues, flamants |
| Orbite | cercles larges, montée lente | vautours, condors, aigles |
| Essaim | nuage qui reste sur place, trajets nerveux | abeilles, moustiques, lucioles, papillons |

3. Le chemin d'un groupe est une courbe fermée autour de son lieu. Un animal placé plus loin en arrière passe au même endroit plus tard.
4. L'allure reste celle de l'espèce : les pattes ne glissent pas.
5. Nombre montré par espèce : jusqu'à 300 pour un banc, 200 pour une nuée ou un essaim, 40 pour un troupeau.
6. Chaque biome émergé a au moins deux espèces terrestres, deux volantes et un insecte là où sa température le permet ;
   la mer a au moins un banc à chaque profondeur.
7. Les grands animaux contournent le joueur (T265).

## Essais prévus

- Troupeau, banc et vol en V : cap moyen commun, écart faible entre voisins ; aucun animal immobile ni plus rapide que sa fuite.
- Continuité : pas de saut de place ni de cap d'une image à l'autre.
- Couverture : la règle 6, biome par biome.
- Coût mesuré dans la savane, en mer et au milieu d'une nuée.
