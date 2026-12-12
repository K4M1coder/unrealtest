# Veille : herbe dense

Étudié le 2026-12-12 par transcription (`docs/procedures/veille-video.md`). Rien n'est encore essayé ici.

## Ce que font les sources

| Technique | Source | Apport pour la planète |
|---|---|---|
| Modèle PCG « runtime grass GPU » : points créés sur GPU par nœud HLSL, grille autour du joueur | [AI Arts](https://www.youtube.com/watch?v=zrCGI3iyMQ0), [tutoriel PCG](https://www.youtube.com/watch?v=Eq_3pJN7F74), [Epic](https://dev.epicgames.com/community/learning/tutorials/PWaVj/gpu-grass-generation-in-unreal-engine-5-8-with-pcg-and-custom-hlsl) | Le modèle lit un Landscape : il faudrait notre propre nœud de points |
| Touffes épaisses plutôt que brins isolés : plus dense pour moins d'instances | [AI Arts](https://www.youtube.com/watch?v=zrCGI3iyMQ0) | Applicable tout de suite à notre semis |
| Invalidation du cache d'ombres « static » pour l'herbe qui ondule, champ de distance coupé, vent coupé au loin | [AI Arts](https://www.youtube.com/watch?v=zrCGI3iyMQ0) | Applicable à nos composants d'instances ; vise notre poste d'ombres (2,5 ms) |
| Cartes croisées et instanciation GPU par calcul | [Comment les jeux dessinent l'herbe](https://www.youtube.com/watch?v=2drFXBSvn4E) | Principe général ; les cartes servent au plan lointain |

## Décision

1. Tapis dans notre semis existant (T076), avec touffes épaisses et les réglages d'ombres ci-dessus : il suit
   déjà la rotation de la planète.
2. Mesurer. S'il coûte trop cher, essayer PCG sur GPU avec un nœud écrit pour la planète, et vérifier d'abord
   que les instances GPU supportent la rotation du monde.

## Pas trouvé

La démo Unity évoquée par le titulaire (forêt dense et rochers) n'a pas été identifiée : il faut son lien.
