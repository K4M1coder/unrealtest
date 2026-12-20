# Lots : jusqu'où avancer une fonction (R94)

Demande du titulaire (18/12) : aller le plus vite possible, en largeur. Chaque lot fixe, critère par critère, le
niveau à atteindre. Une fonction qui a atteint la cible du lot en cours **s'arrête là** : on passe à la suivante.
Le détail et la finition attendent leur lot.

Définition machine : `docs/lots.json`. État : `python Scripts/agent/lots.py` (lot en cours et critères manquants),
`--all` pour tous les lots. Les notes viennent de `docs/tracking.json` (`tasks.py score`).

## Niveaux

| Niveau | Nom | Quand on s'arrête |
|---|---|---|
| 1 | présent | La fonction existe en jeu et se teste ; défauts acceptés, notés pour plus tard |
| 2 | correct | Vue en jeu sur la grande planète, testée, aucun défaut bloquant |
| 3 | fini | Au niveau des références visées (Unrecord, The Forest, Star Citizen…) |

## Lots (jalons)

| Lot | But | Cible |
|---|---|---|
| L0 | Grande planète par défaut : 100 km de rayon ou plus, réglable, prête pour de grandes planètes (R93). La planète de 3 km est abandonnée | G20, D6, D13 à 2 ; E4 à 1 |
| L1 | Boucle de jeu complète sur la grande planète : transitions, sol-orbite-sol, lointain, images/s mesurées, 15 min sans erreur, budgets, réglages des touches, version empaquetée | 10 critères à 1 |
| L2 | Monde peuplé, versions simples acceptées : vent, fonds marins, points d'intérêt, grottes, déserts, faune, destruction, tenues | 18 critères à 1 |
| L3 | Espace : lune, système solaire, orbites, étoiles, parc de véhicules | 7 critères à 1 |
| L4 | Correct partout | tous les critères de jeu (A à E, G) à 2 |
| L5 | Finition | tous à 3 |
| L6 | Mondes déclinés (R102) : biomes propres aux lunes, aux autres planètes, systèmes et galaxies. Attend que les composants soient mûrs : ne pas commencer avant L5 | G26 à 2 |

## Règles

1. On travaille dans le lot en cours (`lots.py`). Une tâche dont les critères ont déjà atteint la cible du lot est
   **différée**, même si elle est ouverte ou « à juger ».
2. Le jugement visuel du titulaire n'est demandé qu'au passage d'un lot, pas pour chaque détail.
3. Un défaut trouvé en chemin est noté (tâche du lot où il compte) et non corrigé sur-le-champ, sauf s'il bloque
   la cible du lot en cours (plantage, régression, essai rouge).
4. Un critère monte d'un niveau avec une preuve (`tasks.py score ... --proof`) ; le lot est atteint quand
   `lots.py` ne liste plus rien pour lui.
5. Le cadre de spécification (critères F) suit sa propre file et alterne avec le jeu, sans lot.
