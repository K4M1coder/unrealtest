# L2 — nage procédurale (C16), niveau 1

Date : 2026-12-19. Planète de 100 km, jeu autonome, mer côtière (`water:warmsea`).

Commande : `DAYLIGHT=1 sh Scripts/agent/swim_look.sh` (entrée simulée par `PlanetInput.Simulate`, le chemin des vraies
touches ; caméra latérale à 3,8 m).

| Phase | Vitesse mesurée | Ce qu'on voit (`L2_C16_nage.jpg`) |
|---|---|---|
| Repos (3 vues) | 16 à 55 cm/s (houle) | sur-place vertical, bras en godille, tête hors de l'eau |
| Avant | 246 à 258 cm/s | corps à l'horizontale, bras tendus vers l'avant, jambes en battement |
| Avant + boost | 397 à 401 cm/s | crawl : bras alternés, roulis du corps, tête de côté |

Ce qui le produit : règles pures `PlanetSwim` (allure avec hystérésis, tangage, roulis, inclinaison de houle, phase selon
la distance) et couche procédurale `CR_PlanetSwim` (T150, T152) ; 7 essais `CodexMCPTest.Swim.*` verts.

Limites : les clips de base restent ceux d'origine (essais Mixamo et GKC refusés ou en attente du jugement du titulaire,
T158, T160, T175) ; pas de Blend Space synchronisé (T151) ; le courant n'agit pas encore sur la pose.
Jugement en mouvement du titulaire à demander au passage du lot.
