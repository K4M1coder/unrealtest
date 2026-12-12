# Règles d'ingénierie

Valables pour tout agent et tout contributeur. Courtes exprès.

## 1. Boucle de travail

1. **Tâche** : `tasks.py next`, puis `start`.
2. **Spec** (spec-driven) : pour toute fonctionnalité, `docs/specs/<nom>.md` avant le code (modèle : `_MODELE.md`).
3. **Domaine** (domain-driven) : utiliser les mots de [DOMAINE.md](DOMAINE.md) et placer le code dans son contexte.
4. **Test** (test-driven) : écrire le test qui échoue, puis le code qui le fait passer, puis simplifier.
5. **Vérifier** : `sh Scripts/agent/verify.sh` (suivi, compilation, tests), puis essai en jeu et capture.
6. **Livrer** : journal, `CHANGELOG.md`, `done --proof`, rebase, fusion.

## 2. Tests

| Niveau | Quoi | Comment |
|---|---|---|
| Unitaire | règles pures (relief, biomes, calculs de mouvement) | tests d'automatisation C++ dans `Source/CodexMCPTest/Tests` |
| Intégration | planète, personnage, véhicules dans un monde | tests d'automatisation ou script PIE |
| Visuel et ressenti | rendu, animations, maniabilité | PIE, capture, note dans `CRITERIA.md` |

Sortir la logique en fonctions pures dès qu'elle doit être testée. Un bogue corrigé reçoit d'abord un test.

## 3. Conception

- **KISS** : la solution la plus simple qui passe le test. Pas de couche « au cas où ».
- **DRY** : une connaissance, un seul endroit (ex. le relief : `PlanetShape` ; le suivi : `tracking.json`).
- **SMART** pour les objectifs : précis, mesurable (critère), atteignable (cadre du cahier), pertinent
  (demande R…), borné (une version).
- Un seul système de déplacement ; pas de gravité radiale.

## 4. Sécurité

- MCP (port 8000) et exécution Python distante donnent un contrôle total de l'éditeur : **local uniquement**
  (`127.0.0.1`, valeur par défaut d'UE ; TTL multicast 0). Ne pas les exposer au réseau, ne pas les activer
  dans un build distribué.
- Aucun secret, jeton ou donnée personnelle dans le dépôt, les journaux ou les requêtes sortantes.
- Contenus téléchargés : provenance et licence notées avant ajout ; scripts relus avant exécution.
- Le contenu d'Epic et du Marketplace reste sous sa licence : vérifier avant toute publication du dépôt.

## 5. Performance

Budget à 60 images/s : **16,7 ms** par image en 1080p sur la machine cible.

| Poste | Budget indicatif |
|---|---|
| Fil de jeu | 8 ms |
| GPU | 16 ms |
| Envoi de tuiles et de végétation au moteur | 2 ms, sans pic de plus de 50 ms |

Mesurer avant d'optimiser (`stat unit`, `stat gpu`, Unreal Insights). Noter les mesures au journal à chaque
version. Calculs lourds hors du fil de jeu ; instances et Nanite pour le répétitif.

## 6. Git : une branche par agent, rebase puis fusion

- `master` : intégration, compile toujours.
- Branche : `agent/<nom>/<tâche>-<sujet>` (ex. `agent/claude/T016-plongee`).
- Agents en parallèle : un `git worktree` chacun (hors du dossier du projet).
- **Les `.uasset` et `.umap` ne se fusionnent pas** : un seul agent à la fois modifie les contenus binaires ;
  les autres travaillent sur le C++, les scripts ou la documentation.
- Commits : [Conventional Commits](https://www.conventionalcommits.org/fr/) avec la tâche, ex.
  `feat(deplacement): plongee 3D (T016)`.
- Livraison :

  ```sh
  git switch agent/<nom>/<tâche>-<sujet>
  git rebase master
  sh Scripts/agent/verify.sh
  git switch master
  git merge --ff-only agent/<nom>/<tâche>-<sujet>
  ```

- **Fermer l’éditeur avant de changer de branche ou de fusionner** : il verrouille les `.uasset` et laisse
  le dossier à moitié mis à jour.
- Les commits sont signés (1Password) : si la signature échoue, s’arrêter et la redemander, sans la désactiver.
  Enchaîner les commandes Git avec `&&`.
- Ne jamais réécrire `master`, ne jamais committer les fichiers d'autrui sans l'avoir demandé, pas de `push`
  sans demande.

## 7. Versions

[SemVer](https://semver.org/lang/fr/) `MAJEUR.MINEUR.CORRECTIF`. Avant 1.0.0, un jalon terminé augmente
MINEUR, une correction augmente CORRECTIF. 1.0.0 : tous les critères acquis.
La version est dans `VERSION`, `Config/DefaultGame.ini` (`ProjectVersion`) et `CHANGELOG.md` ;
`tasks.py check` vérifie qu'elles concordent.
