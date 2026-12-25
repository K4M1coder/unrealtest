# Spec : l'étude « Échelle cosmique » face au jeu

Demande D179, exigence R131, tâche T276. Lue le 2026-12-25 : la synthèse en entier, et dans le document technique les §1.1, §18, §25.2 à §25.5,
§29.5, §29.6 et §30.5. Le reste (son, vivant, cartes, cosmologie, historique) n'est pas encore lu.

L'étude (`docs/Echelle_cosmique_UE5_v23/`, version 23 du 22 décembre 2026) couvre de l'atome à l'univers observable. Elle le dit elle-même : rien n'y est mesuré
dans le moteur, et ses relecteurs sont des modèles de langage. C'est donc une référence de théorie : une valeur n'entre dans le jeu qu'après mesure.

Le dossier a son propre dépôt Git, privé (D181, R133) : `git -C docs/Echelle_cosmique_UE5_v23 pull` le met à jour. Le dépôt du jeu l'ignore.

## Ce que le jeu fait déjà

| Sujet | Étude | Jeu |
|---|---|---|
| Adresse d'un lieu | Entier de 128 bits par axe | Secteur entier de 64 bits et position en double (`FUniversePosition`). Secteurs de 100 millions de km : couvre plus que l'univers observable, au pas de 0,002 cm |
| Contenu | Calculé d'une graine, rien de stocké | Pareil (galaxie, systèmes, planètes, faune) |
| Rendu | Autour de la caméra, astres lointains réduits et rapprochés | Pareil |
| Surface | Quadtree sur cube-sphère | Pareil, calculé sur le processeur |

## Ce qui se contredit

| Sujet | Étude | Jeu | Position |
|---|---|---|---|
| Tailles et distances | Réelles | 1 % du réel ; étoiles rapprochées environ 100 000 fois | **À trancher par le titulaire** |
| Au-delà d'une galaxie | Amas, toile, horizon | Une seule galaxie, large de 1 000 étoiles | Suit la décision précédente |
| Version du moteur | 5.8 | 5.9 | 5.9 gardée : nos fichiers ne se rouvrent pas en 5.8 |
| Relief | Plaques, drainage, puis détail | Relief par bruit, rivières tracées jusqu'à la mer | Ne pas remplacer d'un coup : toute la planète changerait (R130) |

## À reprendre, du plus utile au moins urgent

1. Mesurer en centiles (p95 et p99) et non en moyenne, sur les scènes au sol : l'étude désigne aussi le sol comme le plus coûteux.
2. Cratères : tailles et âges selon les lois lunaires, profondeur d'un cinquième du diamètre, bord atténué par l'âge. Sert les lunes (T267).
3. Vitesse : paliers comme plafonds, freinage selon ce qui est droit devant, région d'arrivée prête avant de ralentir. À comparer au vol actuel.
4. Lisibilité : barre d'échelle et objet étalon près de l'astre visé, avec le repère (T268) et l'hologramme (T270).
5. Apparition par taille à l'écran (point sous 4 pixels, fondu d'au moins 0,3 s, seuils d'aller et de retour écartés).
6. Garde contre les clignotements de 3 à 30 fois par seconde en vol rapide.

## Écarté pour l'instant

Adresse de 128 bits (la nôtre suffit), monde microscopique, dette de vide, univers en réseau de cellules.
