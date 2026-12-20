# L4 — espace : voyage, sortie, mondes (C10, D7, D11, D12, E3, G21, G22, G23, G25), niveau 2

Date : 2026-12-20. Planète de 100 km de rayon, graine 1337, jeu autonome en 1920 × 1080, lancer de rayons matériel coupé.
120 essais verts, `gait` et `transitions` PASS après ces changements.

## Voyage vers la lune et retour, sans chargement (D7, E3, G21, G23)
`NO_SHOTS=1 sh Scripts/agent/space_look.sh 10000000` → `L4_espace.json`.

| | Durée | Médiane | 99e centile | Pire image |
|---|---|---|---|---|
| Aller | 64,8 s | 16,6 ms | 30,6 ms | 66,9 ms (au décollage) |
| Posé sur la lune | 9,9 s | 16,6 ms | 26,4 ms | 38,3 ms |
| Retour | 45,3 s | 16,7 ms | 27,2 ms | 47,9 ms |
| Posé au départ | 17,2 s | 16,5 ms | 23,9 ms | 40,0 ms |

Deux changements de corps de référence, 5,5 ms au plus, image tournée de 0,07° au plus. Les huit engins sont retrouvés au retour.
**Corrigé (T195)** : une image de 387 ms au retour. Les rivières et lacs étaient calculés et posés en une fois ; ils sont calculés sur un
autre fil et posés par petits lots (1 ms par image), et leur matière reste chargée.
Limite : la médiane est bornée par l'écran (60 Hz) ; 1 image sur 100 dépasse 27 à 31 ms.

## Sortie dans l'espace (C10)
`DAYLIGHT=1 sh Scripts/agent/eva_look.sh` → `L4_C10_eva.json`, planche `L4_C10_orbite.jpg`.
- À 6 km : apesanteur ; poussée dans les six sens, 10 à 13 m/s gagnés en 2 s dans chacun.
- Combinaison complète : casque à visière, sac de survie, vêtements gonflés, gants (aucune peau nue, corrigé ce jour).
- Retour depuis 1 200 m : chute limitée à 60 m/s, échauffement visible, freinage aux propulseurs, debout au sol en 47 s, puis marche.

## Mondes (G22)
`sh Scripts/agent/worlds_look.sh` (tous) et `ONLY=océ` (océanique, `L4_G22_ocean.jpg`) ; les autres types : `L3_mondes.jpg`.
- Les douze sortes de corps existent maintenant dans le système de départ ; l'essai `System.Bodies` l'exige.
- Monde océanique vu en jeu : on arrive sur un rivage sec, la mer à moins de 400 m (essai sur six graines), puis à la plage.
- Géantes et étoile : vues de loin seulement, sans sol.

## Vu d'orbite
Neige en plaques de toutes tailles au lieu de confettis réguliers, pied des volcans lobé au lieu d'un disque net (planche C10).

## Déjà établi, inchangé
Rayons et distances à 1 % (D11, `System.Bodies`), échelles (D12, `L3_D12_echelles.md`), étoiles et saut (G25, `L3_espace.md`).
