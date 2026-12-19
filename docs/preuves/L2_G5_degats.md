# L2 — plantes fauchées par les véhicules, arbres abattus (G5), niveau 1

Date : 2026-12-19. Planète de 100 km, jeu autonome, site d'arrivée (les voitures y sont garées).

Commande : `AIM_TREE=1 DRIVE_S=4 DAYLIGHT=1 sh Scripts/agent/damage_look.sh` : la nageuse monte dans la voiture la
plus proche, le script la tourne vers le bouleau le plus proche (16,6 m) et met les gaz 4 s (moteur Chaos commandé
directement).

Règles (`PlanetDetail`, essai `CodexMCPTest.Detail.VehicleDamage` vu rouge puis vert, 86 essais verts) :
- au-dessus de 1,5 m/s, un véhicule au sol couche les herbes, fleurs et arbustes sous lui (hauteur × 0,2, un peu
  élargis) ; rochers et arbres lointains ne sont pas touchés ;
- au-dessus de 9 m/s, un arbre heurté bascule dans le sens de la course et se couche en 2 s (chute accélérée) ;
- les arbres sont cherchés 0,2 s devant le véhicule : le tronc arrête la voiture dès qu'il est touché.

Mesures (`L2_G5_degats.json`) : 55 km/h au choc, 696 plantes couchées, 1 arbre abattu. Sondes de 1,2 m sur la trace :
94, 78 et 78 plantes couchées pour 4, 2 et 3 debout. Courses précédentes en ligne droite sur 110 à 140 m : 1 571 à
1 917 plantes couchées.

Planche `L2_G5_degats.jpg` : le bouleau avant (debout) et après (couché au sol) ; le cadrage diffère car la planète
tourne sous le joueur pendant la course.

Limites : l'herbe rase couchée se distingue peu de l'herbe debout vue de haut ; les plantes ne se relèvent pas tant
que la cellule n'est pas reconstruite ; pas de débris, d'éclats ni de son ; l'arbre tombé garde sa collision inclinée.
