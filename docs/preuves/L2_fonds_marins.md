# L2 — fonds marins peuplés (B6) et végétation sous-marine (G11), niveau 1

Date : 2026-12-19. Planète de 100 km, graine par défaut, jeu autonome hors éditeur.

Commande : `DAYLIGHT=1 BIOMES="water:warmsea,Underwater" sh Scripts/agent/biome_look.sh`
(`DAYLIGHT` place le soleil au-dessus du site pour la photo seulement).

Ce qui a changé :
- les rochers (paliers 1 et 2, maillage « Rock ») se posent aussi sous l'eau (biomes Underwater et Trench) ;
- une herbe marine est ajoutée au lancement, copiée d'une herbe de prairie, seulement dans un monde de jeu
  (jamais enregistrée dans la carte) ; option `bSeabedLife` ;
- sa densité suit `PlanetSea::SeagrassShare(profondeur, température)` : pleine jusqu'à 12 m, nulle passé 25 m ;
  nulle sous 2 °C, pleine dès 8 °C. Essai `CodexMCPTest.Sea.Seagrass` (vu rouge puis vert), 81 essais verts.

Mesures (`L2_fonds_marins.json`) :

| Site | Fond | Température | Ce qu'on voit au fond |
|---|---|---|---|
| haut-fond côtier le plus chaud (`water:warmsea`) | −9,7 m | 6,5 °C | rochers et touffes d'herbe marine |
| biome Underwater | −18,3 m | −4,1 °C | rochers seuls (trop froid pour l'herbe) |

Planche `L2_fonds_marins.jpg` : ligne 1 et 2 à gauche, haut-fond (nageuse, vue de 60 m, vue à 3 m du fond) ;
puis le site froid (surface, vue de 60 m, vue à 3 m du fond).

Limites : herbe clairsemée et verte de prairie (pas de maillage d'algue dans le projet) ; aucun corail ni faune
(G12 à G14) ; le haut-fond le plus chaud de la planète ne dépasse pas 6,5 °C.
