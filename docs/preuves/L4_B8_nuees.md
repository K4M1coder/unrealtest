# L4 — poussières, cendres, neige soufflée, embruns (B8, E7), niveau 2

Date : 2026-12-20. `DAYLIGHT=1 sh Scripts/agent/drift_look.sh` → `L4_B8_nuees.json`, `L4_B8_nuees.jpg` (volcan, plage), `L4_A5_rivage.jpg`.
Système Niagara `NS_Drift`, matière `M_Drift` éclairée comme le sol ; réglages par biome dans `PlanetDrift.cpp`.

- Désert, savane : poussière au-dessus d'une brise de 0,9 m/s, aucune sous la pluie. Volcan : cendres, posées le long de la pente.
  Neige et glacier : neige soufflée. Rivage marin : embruns à la ligne des brisants, sur 90 m.
- Débit lié au vent commun (celui de la houle, des arbres et des cheveux) : nul au calme, jusqu'à 340 bouffées par seconde en rafale.
- Essai `Drift.Places` : où et quand ; chaque rivage trouvé est au bord de la mer, pas d'une rivière.
- Feuilles, pollen, insectes, flocons et pluie : `Motes` (essais `Motes.*`). Sons par biome : `Ambience.*` ; sons non écoutés par un humain.
Limite : coût en rafale non isolé ; `planet.Drift 0` les coupe.
