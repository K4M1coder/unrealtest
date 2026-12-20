# L4 : animaux modelés et fonds marins (A9, B6, G11, G12, G13, G14) — 2026-12-20

## Faune

Les 40 espèces ont chacune leur corps : volumes fondus en une seule peau fermée (`PlanetSkin`, `PlanetFaunaModel`),
couleurs par sommet, trois niveaux de détail modelés séparément, une instance par animal. La matière `M_Fauna` fait
marcher (hanche et genou), battre des ailes (bras et main, vol plané des grands oiseaux), onduler (poissons de côté,
cétacés de haut en bas) à la cadence qui correspond à la vitesse ; la pluie et la neige s'y déposent.

- Vu en jeu, en gros plan : cheval, cerf, éléphant, yak, mammouth, chameau, sanglier, lézard de feu, tortue marine,
  condor, vautour, goéland, pétrel, chouette, sardine, dauphin, requin blanc, au milieu de leur biome (`L4_G13_faune.jpg`, `L4_G12_mer.jpg`, et les `.json`
  du même nom). Les autres espèces ont été vues sur la planche du modeleur, pas en gros plan dans le jeu.
- Mer : le large et les fosses étaient vides (température de surface appliquée au fond, espèces de surface exclues des
  eaux profondes) et une baleine nageait dans 5 m d'eau. Corrigé : 400 animaux en mer chaude, 148 en mer tempérée ;
  calmar, baudroie et isopode présents dans une fosse, où l'image est noire faute de lumière.
- Essais `Fauna.*` : 11 réussis, dont `Fauna.Model` (chaque peau est fermée, longue d'une unité, pieds au sol,
  données de mouvement valides).
- Relevé : `DAYLIGHT=1 sh Scripts/agent/fauna_look.sh`. Sur trois images du relevé le joueur est à terre : l'outil le
  téléportait en laissant la vue, donc le sol chargé, à l'ancien endroit ; outil corrigé depuis.

## Fonds marins

Posidonie, kelp (3 à 5 m), corail corne-de-cerf, corail cerveau, gorgone, éponge tubulaire et vers des fosses
(`PlanetSeaFlora`) remplacent l'herbe de prairie recopiée. Chacun a sa plage de profondeur et de température, et pousse
par taches (herbiers, récifs) ; le sable tient sur des pentes plus fortes sous l'eau.

- Mer à 30 °C : herbier et récif de 4 à 28 m ; mer à 7 °C : forêt de kelp sur sable, aucun corail
  (`L4_G11_fonds.jpg`, `L4_G11_fonds.json` : six sites).
- Essais `Sea.*` : 3 réussis.

Suite complète : 123 essais réussis, 0 échec ; scénarios `gait` et `transitions` réussis.

## Reste pour le niveau 3

Bouches et pattes plus détaillées, pauses et réactions des animaux (ils marchent sans cesse), prises de vue des fosses.
