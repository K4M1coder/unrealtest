# L2 — grottes explorables (B12), niveau 1

Date : 2026-12-20, reprise le même jour après la remarque D137 du titulaire (T197). Planète de 100 km, graine 1337,
jeu autonome.

Commande : `DAYLIGHT=1 sh Scripts/agent/cave_look.sh` (soleil placé au-dessus du site, pour les images seulement).

Principe (`PlanetCaves`, 5 essais `CodexMCPTest.Caves.*`) :
- un tunnel de 64 m avec deux salles, creusé dans une pente de 15 à 41° et couvert d'au moins 2 m de roche après les
  14 premiers mètres, au-dessus de l'eau ;
- les tuiles fines perdent leurs mailles au droit de la bouche ; un sol plus fin (40 cm) referme le tour ; un rabat de
  15 cm ferme le bord coupé, sous lequel on voyait le vide ;
- le filet de sécurité qui remontait le joueur tombé sous le relief connaît le sol des grottes.

Après la remarque D137 :
- **plus aucune lumière sans source** : les deux lampes invisibles sont retirées. Chaque lueur est placée au milieu d'une
  touffe de 16 à 34 champignons lumineux (vérifié par essai), entourée de lichens lumineux ; trois teintes ;
- **plus de jour au fond** : la lumière du ciel et l'éclairage de nuit, qui traversaient la roche, s'éteignent de 5 m à
  21,5 m de l'entrée. Mesuré à l'intérieur : lumière du ciel 0,0 ;
- pénombre : 7 % des points sondés (axe et deux parois) restent sombres ; moins de 15 % sont noirs ;
- parois bosselées, roche humide, stalactites, stalagmites, piliers, éboulis, cailloux ; mousse et fougères sous le porche.

Mesures (`L2_B12_grottes.json`) : grotte à 882 m du site d'arrivée ; 58 m parcourus en marchant, sans blocage ; pieds à
15,8 m sous la surface.

Planche `L2_B12_grottes.jpg` : la bouche, la sortie vue de l'intérieur, la grande salle dans les deux sens, la seconde salle.

Limites :
- une seule forme de grotte, avec deux sens de virage ; ni embranchement, ni eau, ni faune ;
- l'assombrissement du ciel suit la caméra : depuis le fond, l'extérieur vu par la bouche perd aussi sa lumière de ciel ;
- la texture s'étire par endroits sur la voûte ;
- au loin, les grandes mailles bouchent l'entrée : elle n'apparaît qu'à l'approche.
