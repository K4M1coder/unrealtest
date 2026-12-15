# specfactory

Adopter un projet existant avec Spec Kit, ou en démarrer un. Dossier autonome : Python 3.9 ou plus, aucun
paquet, rien n’est lu en dehors du dossier et du projet désigné.

Disponible aujourd’hui : inventaire (1), rétro-spécification d’un projet avec constitution et relecture par un second
agent (0 à 4, 7), couverture et vérité des tâches (5, 6), achèvement sous forme de correctif (8, 9), installation de
Spec Kit.

    python -m specfactory inventory CHEMIN_DU_PROJET --out CHEMIN_HORS_PROJET.json
    python -m specfactory check CHEMIN_DU_PROJET --out CHEMIN_HORS_PROJET.json --verify "commande de test"
    python -m specfactory install CHEMIN --mode new|adopt [--integration claude]
    python -m specfactory uninstall CHEMIN
    python -m specfactory files CHEMIN
    python -m specfactory cases CHEMIN [--evaluator "commande"]
    python -m specfactory allow|deny CHEMIN FICHIER --reason "pourquoi"
    python -m specfactory describe CHEMIN --feature "..." --name 001-nom --agent "commande" --out DOSSIER [--without-docs]
    python -m specfactory adopt CHEMIN --agent "écrit" --reviewer "relit" --out DOSSIER [--without-docs] [--max-features 12] [--revisions 1]
    python -m specfactory finish CHEMIN --agent "modifie" --verify "test" --out DOSSIER [--request "nouveauté"]
    python -m unittest discover -s tests

`install` demande la commande `specify` (Spec Kit). Il prépare Spec Kit à part, puis ne copie que les fichiers
absents du projet et les inscrit dans `~/.specfactory/` (hors du projet, qui ne peut donc pas dicter quoi
supprimer ; variable `SPECFACTORY_STATE` pour un autre dossier, refusé s’il est dans le projet) ; `uninstall` retire ceux que personne n’a
changés depuis. Un fichier existant (`CLAUDE.md`, par exemple) est laissé tel quel et listé dans `kept`.
`install` écrit aussi `.specify/specfactory.id` : un dossier recréé au même chemin, qui ne le porte pas, n’est pas
touché par `uninstall`. `uninstall` met chaque fichier de côté et le relit avant de l’effacer : ce qu’un autre
programme y a écrit entre-temps est remis en place (sauf s’il écrit dans le fichier mis de côté lui-même, à l’instant
de l’effacement). Il ne retire que les dossiers vides que `install` a créés.
Limite : ne modifiez pas le projet pendant `install` (un lien posé entre le contrôle et l’écriture n’est pas revu).


**Les agents ne reçoivent que les fichiers désignés** dans `specfactory.files`, à la racine du projet : un chemin ou
un motif par ligne (`*` dans un dossier, `**/` à toute profondeur, `dossier/` tout son contenu, `#` commentaire).
Sans cette liste, rien n’est copié. `files` en propose une première, à relire. Un fichier désigné qui ressemble à un
secret est retenu. Il devient un « cas », comme tout fichier de code non désigné.

`cases` montre les cas ; `--evaluator` y ajoute l’avis d’un agent, qui ne reçoit que le chemin, le type, la règle et
le numéro de ligne, jamais un texte du fichier, dans un dossier vide (au mieux « exception » ou « refus » ; il ne
décide rien). Au clavier, `cases` vous demande votre réponse : ouvrez le fichier à la ligne indiquée avant de
répondre. Sinon utilisez `allow` ou `deny`. La réponse est écrite dans `specfactory.decisions.json` et vaut pour le
contenu actuel du fichier : modifié, la question revient. Un cas sur du code fait échouer `describe`, `adopt` et
`finish` ; un correctif qui modifie la liste ou les décisions est signalé. Ce que `--exclude` retire est nommé dans
`excluded`, sans faire échouer.

Limites : un secret d’une forme inconnue, dans un fichier désigné, est copié ; la protection est votre liste.
L’évaluateur, ne voyant rien du contenu, conseille souvent le refus par prudence. Changer la liste ne refait pas
les documents qu’`adopt` a déjà écrits : utilisez un autre `--out`.

`describe` copie les fichiers désignés dans un dossier temporaire et lance votre agent
juste au-dessus (la demande sur son entrée, la spec sur sa sortie), puis contrôle que chaque exigence a un statut
et des preuves `fichier:ligne` qui existent ; une
exigence écrite sous une autre forme (grasse, indentée) est signalée « illisible », et un chemin écrit depuis le
dossier au-dessus de la copie (`project/…`) est ramené au projet. Une exigence coupée sur des lignes indentées est lue
en entier, et ce qui précède le titre `# …` de la spécification (phrase d’introduction, ouverture d’un bloc de code)
n’est pas gardé, ni ce qui suit la fermeture de ce bloc.
Exemple, lecture seule et sans serveur MCP :
`--agent "claude -p --tools Read,Glob,Grep --allowedTools Read,Glob,Grep --strict-mcp-config"`
(`--allowedTools` seul n’enlève pas les autres outils : des commandes Bash de lecture ont été exécutées à l’essai).
Limites : le contrôle vérifie que la ligne existe, pas qu’elle prouve la phrase ; la copie n’est pas une prison
(un agent qui peut lire tout le disque le peut encore, avec vos variables d’environnement et vos réglages
personnels) ; le code copié part chez le fournisseur de l’agent. Sur un projet hostile, utilisez une machine ou un
conteneur isolé. `describe`, `adopt` et `finish` refusent un dossier temporaire (`TMPDIR`, `TEMP`) situé dans le
projet.

`adopt` écrit hors du projet : `features.md`, `memory/constitution.md`, `specs/NNN-nom/spec.md`, `reviews/`, `revisions/` (versions refusées puis corrigées, `--revisions` fois au plus), et dit
les fichiers de code qu’aucune spec ne couvre. `cases` et `withheld` disent ce qui n’a pas été copié (`--evaluator` pour l’avis).
Ce qui est déjà écrit n’est pas redemandé : après un arrêt, relancez
la même commande. Un texte redemandé parce que son fichier manque perd ses anciennes relectures et les corrections qui en découlaient ; si vous copiez
un `--out`, copiez aussi `revisions/`, sinon les corrections sont refaites. Un écart « bloquant » du relecteur donne le code de sortie 1.

`flow start CHEMIN --agent claude --task T001` ouvre la branche `agent/claude/T001` dans un `git worktree` à côté
du projet ; `flow finish … --verify "test"` la rebase sur la branche de départ, lance la vérification puis
fusionne en avance rapide. Rien n’est fusionné sur un conflit, un travail non commité ou un essai en échec.
Contrairement au reste, `flow` écrit dans le dépôt : à employer sur un dépôt de confiance. Les réglages Git
personnels n’étant pas lus, un dépôt à fichiers LFS n’est pas pris en charge.

`changelog start|check|release CHEMIN` crée un `CHANGELOG.md` sans en remplacer un, contrôle son format
(Keep a Changelog) et la version (SemVer, numéros `X.Y.Z` seuls : ni préversion ni métadonnées ; fichier `VERSION`),
puis publie : le numéro suivant se déduit des
rubriques non publiées (retrait : majeur, mineur avant 1.0 ; ajout ou changement : mineur ; correction : correctif).

`rules start CHEMIN` écrit les règles (DDD, SDD, TDD, SOLID, KISS, DRY, SMART, PDCA) dans
`.specify/memory/engineering.md` sans rien remplacer ; `rules check CHEMIN [--since REV]` contrôle ce qu’un
programme peut voir : spécification avec critères d’acceptation, tâches qui nomment un fichier, commits de code
accompagnés d’un essai (retirer un essai, ou le renommer sans le changer, n’en est pas un) et d’une tâche qui existe
dans un `specs/*/tasks.md`. Seuls comptent les fichiers sous `CHEMIN`, même s’il n’est qu’un dossier du dépôt. Un
projet sans spécification ne passe pas. Le reste se juge par la relecture d’un autre agent, et l’outil le dit.

`finish` copie les fichiers désignés (désignez aussi `specs/`, les réglages et les données que les essais lisent),
fait travailler l’agent dans cette copie (`--agent "claude -p --permission-mode acceptEdits --strict-mcp-config"`),
puis lance `--verify` sur une copie neuve où le correctif est appliqué, et rend `changes.patch`, à relire puis appliquer avec `git apply`. La vérification
exécute le code écrit par l’agent. Ni l’agent ni la vérification ne sont enfermés dans la copie : ils tournent sous
votre compte et peuvent modifier le projet d’origine (un fichier qui y change pendant le travail est signalé,
fichiers ignorés par Git exceptés) ; sur un projet ou un agent douteux, utilisez une machine isolée. Sont aussi signalés : un fichier que le correctif crée alors que le
projet en a déjà un de ce nom (non donné à l’agent), et le texte d’une tâche réécrit. `plan.md` et
`tasks.md` rétrospectifs ne sont pas encore produits.

`check` lit `specs/NNN-nom/*.md`. Un fichier de code est couvert quand un de ces documents le nomme par son
chemin complet. Une tâche cochée doit nommer des fichiers présents dans le projet (un nom sans dossier vaut pour
tout fichier de ce nom ; « Node.js » et autres `.js` à majuscule sans dossier sont pris pour des bibliothèques),
et `--verify` doit réussir ;
code de sortie 1 sinon. La commande de `--verify` est donnée par vous et s’exécute dans le projet : sur un
projet inconnu, travaillez sur une copie isolée. Ces contrôles ne disent pas qu’une tâche est bien faite, seulement
que ses fichiers existent et que la vérification passe.

Le framework ne modifie pas le projet analysé (la commande de `--verify`, elle, peut le faire). Les fichiers qui ressemblent à des secrets (nom, clé, jeton, mot de passe ou adresse avec mot de passe ; cette recherche reconnaît des formes courantes et ne garantit pas de tout trouver : ne confiez pas un projet à un agent qui ne doit rien voir de son contenu) sont listés et ne sont copiés vers un agent que sur une exception accordée par vous
vers un agent. Cette reconnaissance n’est pas complète : sur un projet sensible, vérifiez avant.
Les agents et les vérifications lancés ne reçoivent pas les variables `OP_*` (clés de 1Password). Ils tournent
cependant sous votre compte et peuvent lire les autres variables et vos fichiers : ce filtre ne les isole pas de la
machine. Pour un projet ou un agent non fiable, utilisez un compte ou une machine à part.
Les commandes trouvées par l’inventaire sont rapportées, jamais exécutées.
