# Faune : espèces et vie en groupe

Demandes R129 (vivant varié dans tous les biomes), R148 (conduite propre à chaque espèce), D177, D199, D204. Critères G12 (mer), G13 (terre), G14 (air), G27. Tâches T274, T300, T301.
État : codé et vu en jeu le 2026-12-25 (`docs/preuves/T274.md`) ; 908 animaux coûtent environ 1,5 ms par image dans la savane. Corps et matière : `PlanetFaunaModel`, `M_Fauna`. Table et mouvements : `PlanetFauna`.

## Constat

Avant T274, les 40 espèces existaient dans tous les biomes, mais chaque animal tourne en rond autour du centre de son groupe
(`MemberOffset`), chacun dans son sens. Rien ne ressemble à un troupeau, à un banc ou à une nuée. Un groupe montre au plus 40 animaux.

## Vie des groupes (T300, demandes D199 et D204)

La règle « aucun état » de T274 ne vaut plus pour ces animaux : un troupeau sur des courbes écrites d'avance ne réagit à rien. Chaque animal est
maintenant une entité de **Mass**, l'outil de foule d'Unreal, dans un monde d'entités propre à la faune (décision K33). Ce que la graine fixe
toujours : le lieu du groupe, son espèce et son nombre. Ce qui est vécu : sa place, son humeur, ce qu'il fait.

- `PlanetHerd` : les règles, sans objet du moteur, essayées seules. `Think` décide pour le groupe, `Move` pour chaque animal.
- `PlanetHerdMass` : les entités, réparties sur tous les cœurs. `PlanetFaunaView` : le sol sous les pattes et le dessin.
- La journée d'un groupe : paître, se reposer (couché, avec des guetteurs debout), marcher, regarder, fuir ; pour un chasseur, approcher et poursuivre.
- Une ligne par espèce : taille des groupes, écart, parts de la journée, distances de vue et de fuite, forme en marche, virage, élan, jeunes.
- Un animal avance toujours dans le sens de son nez, tourne selon son poids et freine derrière celui qui le précède.

### Ce que disent les mesures, et ce que le jeu en fait

| Mesuré dans la nature | Dans le jeu |
|---|---|
| Un étourneau suit ses 6 ou 7 plus proches voisins, quelle que soit la distance [1] ; le plus proche vole à côté, pas devant [1] | 7 plus proches voisins pour les oiseaux, plus de place laissée devant |
| Voisins à 1,1 m et 10,6 m/s en moyenne [2] | écart de 3 envergures, soit 1,1 m ; 9,5 m/s |
| Une frayeur traverse une nuée à 13,4 m/s [2], un virage à 20 à 40 m/s [3] | même vitesse de proche en proche : 13,4 et 25 m/s |
| L'onde visible vient d'oiseaux et de poissons qui roulent sur le côté [2] | chacun roule et revient en 0,6 s quand l'alerte l'atteint |
| Face à une attaque rapide, la nuée éclate (« flash expansion »), puis se scinde ou se referme [4] | éclatement de 0,9 s quand ce qui arrive va vite |
| Les poissons s'attirent et règlent leur allure ; ils s'alignent peu [5] et suivent surtout le plus proche [6] | 3 plus proches, alignement réduit, allure réglée sur le plus proche |
| Une alerte traverse un banc d'anchois à 7,45 m/s [7] | même vitesse |
| Caribous : l'influence d'un voisin baisse avec la distance, sans limite nette ; les petits se tiennent près sans s'aligner ; les vieux mâles sont plus indépendants [8] | poids qui décroît avec la distance ; petits et vieux mâles à part |
| Bison d'Europe : lève la tête à 110 m, part à 77 m (de 5 à 300), charge à 21 m [9] | 110, 77 et 21,6 m ; il fait face d'abord, puis s'éloigne, et ne galope qu'au dernier moment. Il ne charge pas |
| Cerf mulet : 96 % partent à moins de 100 m d'un marcheur hors sentier [10] | cerf : vue 200 m, fuite 85 m |
| Renne : fuit de 5 à 500 m [11], de moins loin quand le groupe est grand [12] ; les poissons aussi [13] | distance réduite avec le nombre pour ces espèces ; humeur propre à chaque groupe |
| Le bison part dans le sens où regardait la majorité, les autres suivent de proche en proche ; ce sont surtout des femelles adultes qui lancent le départ [14] | départ étalé sur plusieurs secondes depuis le meneur, toujours un adulte. Le vote n'est pas fait |
| Loups : deux règles suffisent à encercler, approcher jusqu'à une distance sûre puis s'écarter des autres [15] | même règle pour les meutes |

Choisi, non mesuré : vitesse d'une alerte dans un troupeau terrestre (25 m/s), étalement d'un départ, distances des espèces absentes de ce tableau.
Pas fait : la fusion et la scission des groupes d'heure en heure (gazelles [16]), le changement de meneur à chaque départ (moutons [17]).

### Économie, et ce que font d'autres jeux

- Le groupe est lui-même un agent qui décide, et ses membres ne calculent que leur pas : c'est aussi le choix de *Horizon Zero Dawn* [18]. *theHunter* donne à
  chaque troupeau un meneur et un horaire, les autres suivent quand ils ont fini [19].
- Fréquence selon la distance : à chaque image de près, puis tous les 0,03, 0,06 et 0,12 s ; rien pour un groupe trop loin pour être vu.
- Entre deux pas, un animal lointain continue tout droit. Le sol est lu carré par carré, 220 points au plus par image.
- Aucune des pages sur Mass consultées ne donne de coût mesuré : seuls nos relevés font foi (preuve T301).

### Sources

Lu dans le texte : [2], [3], [4], [8], [9], [18], une partie de [1] et de [19]. Résumé des auteurs seulement : [5], [6]. Par un résumé de recherche seulement : les autres, à relire
avant de s'appuyer sur un chiffre fin.

1. Ballerini et al. 2008, PNAS, [arXiv 0709.1916](https://arxiv.org/abs/0709.1916). 2. Hemelrijk et al. 2015, [PMC4564680](https://pmc.ncbi.nlm.nih.gov/articles/PMC4564680), qui cite Procaccini 2011.
3. Attanasi et al. 2014, [PMC4173114](https://pmc.ncbi.nlm.nih.gov/articles/PMC4173114). 4. Storms et al. 2019, [PMC6404399](https://pmc.ncbi.nlm.nih.gov/articles/PMC6404399).
5. Katz et al. 2011, [PMC3219133](https://pmc.ncbi.nlm.nih.gov/articles/PMC3219133). 6. Herbert-Read et al. 2011, PNAS 108(46). 7. Gerlotto et al. 2006, [IRD](https://www.documentation.ird.fr/hor/fdi:010037613).
8. Torney et al. 2018, [PMC5882989](https://pmc.ncbi.nlm.nih.gov/articles/PMC5882989). 9. Bison de Białowieża, 465 mesures, [PMC6070204](https://pmc.ncbi.nlm.nih.gov/articles/PMC6070204).
10. Taylor et Knight 2003, par la [synthèse de l'USGS](https://pubs.usgs.gov/publication/sir20255014/full). 11. Hansen et Aanes, [NTNU](https://ntnuopen.ntnu.no/ntnu-xmlui/handle/11250/2459232).
12. Rennes de Forolhogna, 2006, [BioOne](https://bioone.org/journals/wildlife-biology/volume-12/issue-4/0909-6396(2006)12[403:FBFRRT]2.0.CO;2/Flight-by-feral-reindeer-Rangifer-tarandus-tarandus-in-response-to/10.2981/0909-6396(2006)12[403:FBFRRT]2.0.CO;2.full).
13. Stankowich et Blumstein 2005, [PMC1559976](https://pmc.ncbi.nlm.nih.gov/articles/PMC1559976). 14. Ramos et al. 2015, [HAL](https://hal.archives-ouvertes.fr/hal-01298680).
15. Muro et al. 2011, [résumé](https://phys.org/news/2011-10-wolf-strategy-simple.html). 16. Gazelles de Thomson, [PMC5882983](https://pmc.ncbi.nlm.nih.gov/articles/PMC5882983). 17. Gómez-Nava et al. 2022, [Nature Physics](https://dx.doi.org/10.1038/s41567-022-01769-8).
18. [Horizon Zero Dawn](https://gamedeveloper.com/design/behind-the-ai-of-horizon-zero-dawn-part-1-). 19. [theHunter](https://www.gamedeveloper.com/design/thehunter-call-of-the-wild-designing-believable-simulated-animal-ai).

### Essais

`HerdSizes`, `HerdBodies`, `HerdFears`, `HerdDays`, `HerdNews` ; en jeu, `sh Scripts/agent/herd_look.sh`.

## Règles de T274 encore valables pour les essaims et les vols en orbite

1. Pour les essaims et les oiseaux qui orbitent, la place reste une fonction de la graine, du groupe, du numéro et du temps.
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
