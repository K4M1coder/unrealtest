# L2 : biomes identifiables (B13, B15 au niveau 1), 19/12/2026

`sh Scripts/agent/biome_look.sh` (100 km de rayon) : téléportation dans chaque biome, capture à hauteur d'yeux puis à
60 m (`L2_biomes.jpg`, deux colonnes : yeux, 60 m ; `L2_biomes.json`).

Ordre des lignes : désert, rochers, forêt, forêt de montagne, forêt tropicale, savane, glacier, volcanique, mer.

- B13 : le désert (sable, blocs, oasis traversée par une rivière) et les falaises (paroi rocheuse abrupte, blocs en
  pente) se reconnaissent comme des lieux distincts.
- B15 : forêt dense (58 000 plantes autour du joueur, sous-bois), forêt tropicale (fougères), forêt de montagne,
  blocs et parois rocheuses. Niveau 1 (présent) ; le niveau des démos de référence reste à atteindre.

Défauts notés : volcanique peu crédible (disques de mousse verts sur la cendre) ; fond marin vide (0 plante, B6).
