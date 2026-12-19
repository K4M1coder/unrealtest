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

## Pistes fournies par l'utilisateur (2026-12-12, non vérifiées)

Résumé compilé hors du projet. Plusieurs liens y semblent croisés (le libellé ne correspond pas à
l'adresse) : retrouver la source avant de s'appuyer dessus.

| Piste | Ce qu'elle apporte | Pour ce projet |
|---|---|---|
| Nanite Foliage (documentation Epic, annoncée pour 5.9) | Assemblages, voxels, skinning pour les grands mondes | Projet désormais en 5.9 : fonctionnement et coût à vérifier |
| Analyse de Landscape Grass (spacerad.io) | HISM diffusés selon la distance de fin de chaque variété | Même principe que nos anneaux par distance |
| Budgets indicatifs (blog StraySpark) | Herbe 50–80 m, arbustes 100–150 m | Repère pour l'anneau lointain, à mesurer |
| Rendu piloté par GPU, « Virtual Grass » (traceyang.com) | Élagage par instance sur GPU, herbe générée depuis les tuiles Landscape | Piste si le CPU limite ; suppose des tuiles de terrain |
| PCG « Runtime Grass GPU » (tutoriel 5.7) | Génération à l'exécution, partitionnée | Modèle Landscape : orientation planétaire à vérifier |
| Plugins Fab (renderer GPU instancié, Dynamic Grass System) | Herbe GPU, herbe interactive | Bancs d'essai des auteurs seulement : comparer au natif avant adoption |

## Audit fourni par l'utilisateur (2026-12-12, non revérifié ici)

Rédigé hors du projet pour UE 5.9 ; le projet est désormais en 5.9 et n'a pas de Landscape. Les techniques restent à valider dans ce projet.

- Nanite Foliage (assemblages, voxels, skinning) : encore expérimental en 5.9 selon la documentation citée.
- « GPU Instanced Foliage & Grass Renderer » : produit Unity, à écarter (corrige le tableau ci-dessus).
- Dynamic Grass System : interaction (feu, coupe, déformation), pas un rendu à longue distance.
- Bancs d'essai Reddit et « Virtual Grass » : comparaisons non équivalentes, ne pas généraliser les gains.
- Principe retenu : plusieurs représentations selon la taille à l'écran, le matériau du sol en dernier.
  Une touffe de 30 cm fait environ 2 pixels à 150 m en 1080p (FOV vertical 60°).
- Piste pour plus loin ou moins cher : PCG GPU avec HLSL (tutoriel UE 5.8 cité), à essayer sans Landscape.
