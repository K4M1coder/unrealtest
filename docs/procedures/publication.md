# Publier l’édition publique (R162)

Le dépôt public est https://github.com/K4M1coder/unrealtest, branche `main`. Il ne reçoit jamais la branche de travail : elle contient
des packs sous licence. Il reçoit une copie filtrée, **sur demande du titulaire à chaque fois**.

1. Tout est validé localement et `docs/` est à jour.
2. `git fetch public` puis `python Scripts/agent/publish.py <dossier neuf>` : rejoue chaque commit depuis la dernière publication, sans les
   fichiers exclus, avec l’identité GitHub publique ; ajoute un dernier commit avec les ressources du projet et la section de
   `edition-publique.md` dans le README. Le script n’envoie rien. Il s’arrête en erreur s’il trouve un secret, une adresse, un nom privé
   ou un fichier trop lourd : corriger, jamais passer outre.
3. Relire la liste des fichiers de `Content` publiés. Une nouvelle ressource n’entre que si nos scripts l’ont fabriquée (listes en tête du
   script) ; une copie d’un contenu d’Epic, de Fab, de Mixamo ou de KitBash n’entre jamais.
4. `git fsck` dans le dossier, clone de contrôle, `python Scripts/agent/test_security.py` dans le clone.
5. Avancer `main` sans forcer, avec l’adresse complète : `git push https://github.com/K4M1coder/unrealtest.git main:main` depuis le
   dossier. L’adresse d’envoi du distant `public` reste désactivée exprès dans le dépôt de travail.
6. Cloner sans compte pour vérifier, puis ajouter `commit-map.tsv` du dossier à `.git/unrealtest-commit-map.tsv` et consigner au journal.

En cas de refus parce que le distant a avancé : regarder ce qui a changé, ne jamais forcer.
