# specfactory

Adopter un projet existant avec Spec Kit, ou en démarrer un. Dossier autonome : Python 3.9 ou plus, aucun
paquet, rien n’est lu en dehors du dossier et du projet désigné.

Disponible aujourd’hui : l’inventaire (étape 1), la couverture et la vérité des tâches (étapes 5 et 6). Le reste
(faits, constitution, rétro-spécifications, achèvement) n’est pas encore écrit.

    python -m specfactory inventory CHEMIN_DU_PROJET --out CHEMIN_HORS_PROJET.json
    python -m specfactory check CHEMIN_DU_PROJET --out CHEMIN_HORS_PROJET.json --verify "commande de test"
    python -m specfactory install CHEMIN --mode new|adopt [--integration claude]
    python -m specfactory uninstall CHEMIN
    python -m unittest discover -s tests

`install` demande la commande `specify` (Spec Kit). Il prépare Spec Kit à part, puis ne copie que les fichiers
absents du projet et les inscrit dans `.specify/specfactory.json` ; `uninstall` retire ceux que personne n’a
changés depuis. Un fichier existant (`CLAUDE.md`, par exemple) est laissé tel quel et listé dans `kept`.

`check` lit `specs/NNN-nom/*.md`. Un fichier de code est couvert quand un de ces documents le nomme par son
chemin complet. Une tâche cochée doit nommer des fichiers présents dans le projet, et `--verify` doit réussir ;
code de sortie 1 sinon. La commande de `--verify` est donnée par vous et s’exécute dans le projet : sur un
projet inconnu, travaillez sur une copie isolée. Ces contrôles ne disent pas qu’une tâche est bien faite, seulement
que ses fichiers existent et que la vérification passe.

Le framework ne modifie pas le projet analysé (la commande de `--verify`, elle, peut le faire). Les fichiers qui ressemblent à des secrets sont listés mais pas lus.
Les commandes trouvées par l’inventaire sont rapportées, jamais exécutées.
