# L3 — système solaire, mondes, repères, étoiles, tailles (G21, G22, G23, G25, D11), niveau 1

Date : 2026-12-20. Planète de départ de 100 km de rayon, graine 1337, jeu autonome en 1920 × 1080.
Essais `CodexMCPTest.System.*` (7) verts ; 109 essais verts en tout ; compilation groupée verte ; `gait` et `transitions` PASS.

## Voyage vers la lune et retour (G21, G23)
Commande : `NO_SHOTS=1 sh Scripts/agent/space_look.sh` (mesures, `L3_lune.json`), puis la même sans `NO_SHOTS` (planche `L3_lune.jpg`).
- Touche **G** : le vaisseau met le cap, décolle et arrive seul. Aller 64,7 s, retour 45,6 s.
- À pied sur la lune : pesanteur 0,165, saut de 7,7 m, la planète de départ visible dans le ciel ; remontée à bord, retour près des véhicules.
- Changement de corps de référence : 2 passages, 5,4 ms au plus, l'image tourne de 0,07° au plus.
- Image médiane 16,7 ms (limite de l'écran), 99e centile 34 ms à l'aller et 32 ms au retour ; pires images 164 et 400 ms.

## Types de mondes (G22)
Commande : `sh Scripts/agent/worlds_look.sh` (`L3_mondes.json`, planche `L3_mondes.jpg`). Vus au sol et parcourus à pied :
rocheuse, atmosphère dense, tempérée, lune, désertique, volcanique, glacée, naine. Étoile et géantes : vues de loin, pas de sol.
Le type océanique existe et passe les essais, mais ce système n'en contient pas : pas encore vu en jeu.

## Étoiles (G25)
Commande : `STAR=0 sh Scripts/agent/space_look.sh`. 1 412 étoiles dans le ciel, toutes tirées de la graine et atteignables ; bande de
la galaxie. Saut vers Roraor (1 084 millions de km, étoile bleutée, 14 corps) en 7,0 s, puis 17 s jusqu'à sa planète tempérée, sortie à pied.

## Tailles (D11)
Rayons et distances à 1 % du réel, vérifiés par `System.Bodies` et lus en jeu : étoile 6 957 km, géante gazeuse 797 km, lune 17,4 km,
planète de départ à 1,51 million de km de l'étoile. Les distances entre étoiles sont bien plus raccourcies (environ 100 000 fois).

## Défauts trouvés et corrigés
- Vaisseau noir près d'une étoile : le « sol » de l'atmosphère cachait la lumière ; l'atmosphère est masquée à cet endroit.
- Arrêt brutal du moteur (assertion `InstanceDataSceneProxy.h`) : les poussières, effets et animaux refaisaient tout leur objet de
  rendu à chaque image. Ils n'envoient plus que leurs changements. Non revu depuis (8 lancements).

## Limites
- Côtes en dents et taches sombres vues d'orbite ; nuages des planètes lointaines en taches régulières.
- Les géantes ne se traversent pas ; un soleil bas laisse le sol lunaire très sombre.
- Les corps sont calculés en C++, pas avec l'outil PCG d'Unreal (R52) : fonctions pures de la graine, calculées sur d'autres fils.
