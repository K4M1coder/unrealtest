A1 [bloquant] `rules.check` accepte un projet sans dossier `specs/` (ou vide) : aucune spécification ni critère d’acceptation n’est alors exigé (specfactory/rules.py:46)
A1 [bloquant] Un commit peut citer `T999` sans que cette tâche existe dans un `tasks.md` ; le contrôle ne vérifie qu’un motif textuel (specfactory/rules.py:73-74)
A1 [bloquant] La présence de n’importe quel fichier classé test, même sans rapport avec le code modifié ou supprimé dans le commit, satisfait « code sans essai » (specfactory/rules.py:75-77)
