# L4 — pantin et relevé (C11), niveau 2

Date : 2026-12-20. Jeu autonome, planète de 100 km. `DAYLIGHT=1 sh Scripts/agent/fall_look.sh` → `L4_C11_chute.json`, `L4_C11_chute.jpg`.

| Cas | Corps à terre | Après le relevé |
|---|---|---|
| À plat | à 13 cm du sol, cadré | debout en 1 s, hanches au centre de la capsule, caméra derrière |
| Pente enneigée | roule d'une centaine de mètres, capsule et vue suivent | debout sur place, vitesse nulle |
| Voyage pendant la chute | — | debout à l'arrivée, marche 18,4 m en 4 s |

Défauts trouvés et corrigés : le corps n'était jamais rattaché à la capsule (personnage ou caméra sous terre) ; le graphe
d'animation gardait la pose couchée après un voyage ; les cheveux s'étiraient au relevé ; la vue passait au-dessus du corps.
`gait` et `transitions` PASS, 121 essais verts. Limite : pas d'animation de relevé dédiée, le corps se redresse en un fondu court.
