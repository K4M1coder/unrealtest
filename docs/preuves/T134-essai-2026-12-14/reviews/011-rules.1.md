A1 [bloquant] `rules.check` ne vérifie jamais que `.specify/memory/engineering.md` existe encore : sa suppression laisse le contrôle réussir (specfactory/rules.py:81-86)
A1 [bloquant] La protection contre les liens/jonctions est une vérification avant écriture, sans revalidation : un lien créé entre `inside` et `mkdir`/`open` peut faire écrire hors projet (specfactory/rules.py:33-40)
A2 [mineur] E4 ne parcourt que les dossiers immédiatement sous `specs/`, pas les sous-dossiers imbriqués (specfactory/rules.py:46)
A2 [mineur] E14 affirme que le README reprend la répartition précise, mais il ne mentionne pas PDCA ni `specfactory check` (README.md:77-80)
