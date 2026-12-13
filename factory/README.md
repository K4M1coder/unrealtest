# specfactory

Adopter un projet existant avec Spec Kit, ou en démarrer un. Dossier autonome : Python 3.9 ou plus, aucun
paquet, rien n’est lu en dehors du dossier et du projet désigné.

Disponible aujourd’hui : inventaire (étape 1), copie de travail et rétro-spécification d’une fonctionnalité (étapes 0, 2
et 4), couverture et vérité des tâches (5 et 6), installation de Spec Kit. Restent la constitution, le découpage en
fonctionnalités, la revue et l’achèvement.

    python -m specfactory inventory CHEMIN_DU_PROJET --out CHEMIN_HORS_PROJET.json
    python -m specfactory check CHEMIN_DU_PROJET --out CHEMIN_HORS_PROJET.json --verify "commande de test"
    python -m specfactory install CHEMIN --mode new|adopt [--integration claude]
    python -m specfactory uninstall CHEMIN
    python -m specfactory describe CHEMIN --feature "..." --name 001-nom --agent "commande" --out DOSSIER [--without-docs]
    python -m unittest discover -s tests

`install` demande la commande `specify` (Spec Kit). Il prépare Spec Kit à part, puis ne copie que les fichiers
absents du projet et les inscrit dans `.specify/specfactory.json` ; `uninstall` retire ceux que personne n’a
changés depuis. Un fichier existant (`CLAUDE.md`, par exemple) est laissé tel quel et listé dans `kept`.

`describe` copie le code (ni secrets, ni réglages, ni binaires) dans un dossier temporaire et lance votre agent
juste au-dessus (la demande sur son entrée, la spec sur sa sortie), puis contrôle que chaque exigence a un statut
et des preuves `fichier:ligne` qui existent. Exemple, lecture seule et sans serveur MCP :
`--agent "claude -p --allowedTools Read,Glob,Grep --strict-mcp-config"`.
Limites : le contrôle vérifie que la ligne existe, pas qu’elle prouve la phrase ; la copie n’est pas une prison
(un agent qui peut lire tout le disque le peut encore, avec vos variables d’environnement et vos réglages
personnels) ; le code copié part chez le fournisseur de l’agent. Sur un projet hostile, utilisez une machine ou un
conteneur isolé.

`check` lit `specs/NNN-nom/*.md`. Un fichier de code est couvert quand un de ces documents le nomme par son
chemin complet. Une tâche cochée doit nommer des fichiers présents dans le projet, et `--verify` doit réussir ;
code de sortie 1 sinon. La commande de `--verify` est donnée par vous et s’exécute dans le projet : sur un
projet inconnu, travaillez sur une copie isolée. Ces contrôles ne disent pas qu’une tâche est bien faite, seulement
que ses fichiers existent et que la vérification passe.

Le framework ne modifie pas le projet analysé (la commande de `--verify`, elle, peut le faire). Les fichiers qui ressemblent à des secrets sont listés mais pas lus.
Les commandes trouvées par l’inventaire sont rapportées, jamais exécutées.
