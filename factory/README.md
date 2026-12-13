# specfactory

Adopter un projet existant avec Spec Kit, ou en démarrer un. Dossier autonome : Python 3.9 ou plus, aucun
paquet, rien n’est lu en dehors du dossier et du projet désigné.

Disponible aujourd’hui : l’étape 1 (inventaire). La suite (faits, spécifications, couverture, achèvement) n’est
pas encore écrite.

    python -m specfactory inventory CHEMIN_DU_PROJET --out CHEMIN_HORS_PROJET.json
    python -m unittest discover -s tests

Le projet analysé n’est jamais modifié. Les fichiers qui ressemblent à des secrets sont listés mais pas lus.
Les commandes trouvées sont rapportées, jamais exécutées.
