# L4 — fluidité et interface (E1, E2, E4, E6, E14), niveau 2

Date : 2026-12-20. Jeu autonome, 1920 × 1080, Arc Pro B60, planète de 100 km, lancer de rayons matériel coupé (T198).

## Images par seconde (`-PlanetQuality=0`, niveau « Fluide » du menu)
`sh Scripts/agent/perf_tune.sh Forest -PlanetQuality=0` → `L4_E2_foret.json` : forêt, 55 400 plantes, médiane **16,6 ms** (60 i/s), 95e centile 18,5 à 19,4 ms.
Le niveau par défaut « Équilibré » donne 44 à 46 i/s en forêt. Limite : l'écran borne la mesure à 60 Hz ; 1 image sur 20 dépasse 18,5 ms.

## À-coups (`sh Scripts/agent/perf_tour.sh -PlanetQuality=0` → `L4_E4_tour.json`)
| | Médiane | 99e centile | Pire | Plus de 50 ms |
|---|---|---|---|---|
| Arrêt, 15 s | 16,5 ms | 22,9 ms | 46 ms | 0 |
| Marche, 30 s | 16,5 ms | 22,4 ms | 26 ms | 0 |
| Course, 30 s | 16,5 ms | 21,9 ms | 44 ms | 0 |
| Avion à 518 m/s, 60 s | 16,6 ms | 31,1 ms | 49 ms | 0 |

**Cause trouvée et corrigée** : une image de 53 à 62 ms revenait toutes les 61,1 s, celle du ramasse-miettes d'Unreal. Sa recherche est
étalée sur les images (`gc.AllowIncrementalReachability`, 2 ms par image). Réserve de textures portée à 3 Go (avertissement à l'écran).
Reste : une téléportation (reconstruction immédiate du sol) prend 1 à 2 s, hors déplacement.

## Interface (`sh Scripts/agent/ui_look.sh`, `L4_E6_interface.jpg`)
- Menu : graine, rayon, trois niveaux d'image, disposition du clavier, touches et manette réglables, sensibilités.
- En jeu : vitesse et altitude en bas à gauche, action possible en bas, aide (H) qui change à pied et en vol. Rien d'autre.
- Essais `Keys.*`, `Menu.*`, `Actions.*` verts. Limite : réglage des touches non cliqué de bout en bout par un humain (T194).
