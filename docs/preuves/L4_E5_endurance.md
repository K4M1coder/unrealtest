# L4, E5 : quinze minutes de jeu (2026-12-20)

`sh Scripts/agent/perf_soak.sh 10000000 900` (planète de 100 km de rayon, marche, vol et téléportations).

- Sortie 0, raison « ok », 900 s écoulées, 149 recentrages de la planète.
- Journal : **0 erreur** ; aucun avertissement répété plus de 13 fois en 15 minutes.
- Jusqu'à 104 338 plantes et 258 tuiles, sans dérive d'une minute à l'autre.
- Les trames de 1,2 à 1,5 s correspondent aux téléportations du scénario (tout le décor est rebâti) ; les minutes
  sans téléportation restent sous 55 ms.
- Ramasse-miettes d'Unreal en mode progressif (`Config/DefaultEngine.ini`).

Mesures : `L4_E5_endurance.json`.
