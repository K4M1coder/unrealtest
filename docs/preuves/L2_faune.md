# L2 — faune marine, terrestre et volante (G12, G13, G14), niveau 1

Date : 2026-12-19. Planète de 100 km, jeu autonome hors éditeur.

Commande : `DAYLIGHT=1 BIOMES="Savanna,Desert,Grassland,Marsh" SPECIES="Vulture,Elephant,..." sh Scripts/agent/fauna_look.sh`
(tournée de 7 biomes sans `SPECIES` ; `DAYLIGHT` place le soleil au-dessus du site, pour la photo seulement).

Ce qui existe :
- la table de 38 espèces et les règles d'habitat (`PlanetFauna`, existant) choisissent les espèces de chaque cellule de
  300 m selon le biome, la température et la profondeur ;
- `UPlanetFaunaComponent` (nouveau, `PlanetFaunaView`) dessine les groupes à moins de 800 m : troupeaux, volées,
  essaims et bancs, avec des formes simples instanciées (quadrupède à quatre pattes qui marchent, oiseau aux ailes
  qui battent, poisson à queue qui bat, petit animal rampant) ; les animaux suivent le relief, les terrestres ne vont
  pas dans l'eau, les marins restent en mer (ni rivière ni lac) ;
- règles pures testées : `Fauna.BodyPlan`, `Fauna.CarryHeight`, `Fauna.ShownCount`, `Fauna.Wing` (vues rouges puis
  vertes) ; 85 essais verts ; scénario `gait.json` PASS.

Relevé (`L2_faune.json`, tournée complète du même jour) :

| Biome | Animaux dessinés | Espèces |
|---|---|---|
| Prairie | 382 | alouette, cheval sauvage |
| Savane | 255 à 305 | éléphant, vautour, ibex, criquet ; en mer voisine dauphin, tortue, sardines |
| Forêt | 36 | cerf, chouette, goéland |
| Plage | 41 | lièvre, cheval, alouette |
| Désert | 165 à 177 | chameau, scorpion, lézard, faucon |
| Marais | 101 | héron, capybara, papillon, cerf |
| Mer côtière | 6 | baleine bleue |

Planche `L2_faune.jpg` : cheval, troupeau d'éléphants, éléphant, cerfs, chameaux, capybara, vautour et héron en vol,
baleine.

Limites : formes géométriques simples, pas de maillages animaux ni d'animation squelettique (A9 et le niveau 2
demandent de vrais modèles) ; petits insectes et alouettes peu lisibles ; aucune fuite à l'approche du joueur ; les
espèces de nuit sont aussi dessinées le jour ; la cuisson de `/Engine/BasicShapes` est ajoutée à la configuration mais
la version empaquetée n'a pas été refaite.
