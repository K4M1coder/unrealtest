# L4 — biomes, relief, matières et sites (A1, A2, A7, B2, B7, B13, E7), niveau 2

Date : 2026-12-20. 100 km, graine 1337. `CLOSE=1 DAYLIGHT=1 sh Scripts/agent/biome_look.sh` → `L4_B2_biomes.jpg` et `.json` : 12 lieux, à 1,8 m, au ras du sol
et de 60 m ; plus `L4_A7_relief.jpg` (neige, pics, forêt de montagne).

- Désert, savane, prairie, forêts continentale, tropicale et de montagne, marais, hauts plateaux, pics, neige, glacier, volcan, plage et fond marin se
  reconnaissent d'un coup d'œil (B2, B13). Aucune zone noire ni brûlée (A2) ; pas d'objet flottant.
- **Corrigé** : crêtes en dents de scie (gradins de falaise de 11 m appliqués à des flancs déjà raides) ; neige mince en taches blanches à bord net, devenue
  un saupoudrage (`L4_A1_neige.jpg`) ; neige sur les rochers du fond de la mer (`L4_B6_fonds.jpg`) ; écume (`L4_A5_rivage.md`).
- Matières : terrain de près et de 60 m sans quadrillage visible (A1) ; sable et roche lisibles à 1 m.

## Sites et PCG (B7, E7)
`KINDS=camp,ruins DAYLIGHT=1 sh Scripts/agent/sites_look.sh` → `L4_B7_camp.jpg`, `L4_B7_ruines.jpg`.
- Deux graphes PCG (`PCG_SiteCamp`, `PCG_SiteRuins`) modifiables dans l'éditeur : grille, nœud « Planet Ground » du projet (relief, pièces à éviter, graine),
  filtre de densité, orientation au hasard, maillages pondérés. 34 pièces autour du camp, 81 dans les ruines. Essai `Sites.OpenGround`.
- E7 : Nanite (arbres et rochers), Niagara (`NS_Drift`), PCG (sites), MetaHuman (personnage visible).
Limites : quai et piste sans habillage PCG ; pièces PCG sans collision ; un seul plan par type de site.
