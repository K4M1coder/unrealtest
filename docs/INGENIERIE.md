# Règles d'ingénierie

Valables pour tout agent et tout contributeur. Courtes exprès.

## 0. Pour arriver dans l’équipe

```sh
export AGENT_NAME=<modèle>-<rôle>          # avant tout autre script
python Scripts/agent/coord.py status       # qui tient quoi
python Scripts/agent/coord.py claim task:T0xx
python Scripts/agent/coord.py claim editor # avant de compiler, tester ou lancer l’éditeur
sh Scripts/agent/verify.sh                 # suivi, compilation, tests (éditeur fermé)
sh Scripts/agent/start_editor.sh
sh Scripts/agent/ue.sh Scripts/agent/pie_start.py
python Scripts/agent/visit.py weather      # ou : biomes Desert Marsh
sh Scripts/agent/ue.sh Scripts/agent/pie_stop.py
sh Scripts/agent/ue.sh Scripts/agent/save_quit.py
python Scripts/agent/coord.py release editor
```

- **Fichiers modifiés ou non suivis qui ne sont pas les vôtres** (`git status`) :
  `PCG_RadialShell_Runtime_Test`, `T_GlobalBiomeColor_Unflipped`. Ils appartiennent au titulaire : ne pas les
  committer ni les annuler. Toujours `git add` fichier par fichier.
- Machine : Windows avec Git Bash, moteur dans `C:\Program Files\Epic Games\UE_5.9`, chemins en dur dans
  `build.sh`, `start_editor.sh` et `ue_python.py`. Le dépôt distant est public : n’y rien pousser, sauf la copie filtrée
  quand le titulaire la demande ([publication](procedures/publication.md), R162).
- Ce qui manque à un agent sans éditeur (autre machine) : tout ce qui est en jeu ; il peut écrire du C++, des
  tests et de la documentation, qu’un autre compilera.

## 1. Boucle de travail

1. **Tâche** : `tasks.py next`, puis `start`.
2. **Spec** (spec-driven) : pour toute fonctionnalité, `docs/specs/<nom>.md` avant le code (modèle : `_MODELE.md`).
3. **Domaine** (domain-driven) : utiliser les mots de [DOMAINE.md](DOMAINE.md) et placer le code dans son contexte.
4. **Test** (test-driven) : écrire le test qui échoue, puis le code qui le fait passer, puis simplifier.
5. **Vérifier** : `sh Scripts/agent/verify.sh` (suivi, compilation, tests), puis essai en jeu et capture.
6. **Documenter dans le même commit que le code** (R108) : spec, journal ou `CHANGELOG.md` ; contrôlé par
   `tasks.py commits`. Une demande du titulaire met aussi à jour les specs et les règles (R109).
7. **Livrer** : journal, `CHANGELOG.md`, `done --proof`, rebase, fusion.

## 2. Tests

| Niveau | Quoi | Comment |
|---|---|---|
| Unitaire | règles pures (relief, biomes, calculs de mouvement) | tests d'automatisation C++ dans `Source/UnrealMCPTest/Tests` |
| Intégration | planète, personnage, véhicules dans un monde | tests d'automatisation ou script PIE |
| Visuel et ressenti | rendu, animations, maniabilité | PIE, capture, note dans `CRITERIA.md` |

Sortir la logique en fonctions pures dès qu'elle doit être testée. Un bogue corrigé reçoit d'abord un test.
Les essais emploient les tailles réelles du jeu (Lune 17,4 km, planètes de 100 km et plus) : à 3 km, des normales nulles et
des rivières sans issue passaient inaperçues.

## 3. Conception

- **KISS** : la solution la plus simple qui passe le test. Pas de couche « au cas où ».
- **DRY** : une connaissance, un seul endroit (ex. le relief : `PlanetShape` ; le suivi : `tracking.json`).
- **SMART** pour les objectifs : précis, mesurable (critère), atteignable (cadre du cahier), pertinent
  (demande R…), borné (une version).
- Un seul système de déplacement ; pas de gravité radiale.

## 4. Sécurité

- MCP (port 8000 du titulaire, 8010 de l’éditeur des agents) et exécution Python distante donnent un contrôle total de l'éditeur : **local uniquement**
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

## Relecture indépendante

Un changement est **important** s’il touche à la sécurité, écrit dans un projet tiers, change un format enregistré
ou le cœur des déplacements. Sa tâche est marquée (`tasks.py require-review T…`) : `done` refuse alors de la clore
sans la relecture d’un autre agent (`tasks.py review T… --agent codex --verdict accepte --proof …`) portant sur le
même code.

## 6. Git : une branche par agent, rebase puis fusion

- `master` : intégration, compile toujours. `main` la suit : `git fetch . master:main` après chaque fusion.
- Branche : `agent/<nom>/<tâche>-<sujet>` (ex. `agent/claude/T016-plongee`).
- Agents en parallèle : un `git worktree` chacun (hors du dossier du projet).
- **Les `.uasset` et `.umap` ne se fusionnent pas** : un seul agent à la fois modifie les contenus binaires ;
  les autres travaillent sur le C++, les scripts ou la documentation.
- Délégation (Codex, Claude, autres, par ACP ou CLI) : en parallèle seulement si les tâches sont indépendantes
  et utiles ainsi ; jamais pendant une mesure de performance.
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

### Plusieurs agents à la fois, et reprise

`Scripts/agent/coord.py` (`--help`) tient des réservations partagées par toutes les copies de travail, qui
expirent sans signe de vie (45 min). Donner à chaque agent un nom `<modèle>-<rôle>` : `export AGENT_NAME=codex-herbe`, `gemini-ocean`,
`qwen-docs`, `claude-integration`. Seuls Git, Python 3 et un terminal `sh` sont nécessaires ; le serveur MCP
de l’éditeur est un confort, les scripts `ue.sh`, `build.sh` et `test.sh` suffisent sans lui.

1. Avant de commencer : `coord.py claim task:T076`, puis un `git worktree` sur sa branche.
2. Avant d’utiliser l’éditeur ou de compiler : `coord.py claim editor` (les scripts refusent si un autre le tient),
   et `coord.py release editor` dès que possible. Un asset binaire modifié : `claim asset:/Game/...`.
3. À chaque étape : `coord.py note T076 "fait / reste / piège"` (renouvelle les réservations).
4. Fin : commit, `tasks.py done`, `release`.
5. Reprise d’un agent arrêté (crash, crédits épuisés) : `coord.py status`, `coord.py handoff T076`, puis
   `claim`. Vérifier l’état réel (diff, compilation) avant de se fier aux notes.

`docs/tracking.json` et le journal ne sont modifiés que par l’agent qui intègre dans `master`.

## 7. Versions

[SemVer](https://semver.org/lang/fr/) `MAJEUR.MINEUR.CORRECTIF`. Avant 1.0.0, un jalon terminé augmente
MINEUR, une correction augmente CORRECTIF. 1.0.0 : tous les critères acquis.
La version est dans `VERSION`, `Config/DefaultGame.ini` (`ProjectVersion`) et `CHANGELOG.md` ;
`tasks.py check` vérifie qu'elles concordent.
