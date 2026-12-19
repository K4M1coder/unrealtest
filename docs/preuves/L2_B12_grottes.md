# L2 — grottes explorables (B12), niveau 1

Date : 2026-12-20. Planète de 100 km, graine 1337, jeu autonome.

Commande : `DAYLIGHT=1 sh Scripts/agent/cave_look.sh` (soleil placé au-dessus du site, pour les images seulement).

Principe (`PlanetCaves`, 3 essais `CodexMCPTest.Caves.*` vus rouges puis verts, 95 essais verts en tout) :
- une grotte est un cinquième type de site : un tunnel de 64 m avec deux salles, creusé dans une pente de 15 à 41° ;
- la colline le couvre d'au moins 2 m de roche après les 14 premiers mètres, et il reste au-dessus de l'eau ;
- le relief n'étant qu'une hauteur par direction, les tuiles fines perdent leurs mailles et leurs jupes au droit de la
  bouche ; un sol plus fin (40 cm) referme le tour, coupé sur la ligne où le tunnel sort de terre ;
- le filet de sécurité qui remontait le joueur tombé sous le relief connaît maintenant le sol des grottes.

Mesures (`L2_B12_grottes.json`) : grotte à 882 m du site d'arrivée. Le personnage y entre en marchant et parcourt
58 m sans blocage ni remontée ; ses pieds sont alors à 15,8 m sous la surface.

Planche `L2_B12_grottes.jpg` : la bouche, la sortie vue de l'intérieur, la grande salle, la seconde salle.

Limites :
- une seule forme de grotte, avec deux sens de virage ; ni embranchement, ni eau, ni concrétions, ni faune ;
- les deux salles sont éclairées par une lumière sans source visible ;
- des pastilles claires apparaissent dans les pas du personnage (traces prévues pour l'extérieur) ;
- au loin, les grandes mailles bouchent l'entrée : elle n'apparaît qu'à l'approche.
