# Fichiers désignés et agent évaluateur : plan de réalisation

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans. Steps use checkbox (`- [ ]`) syntax.

**Goal:** les agents de l’usine ne reçoivent que les fichiers désignés ; les cas remontent, un agent les évalue,
l’utilisateur décide.

**Architecture:** un module `factory/specfactory/designation.py` tient la liste, les décisions, les cas et la copie ;
`describe`, `adopt` et `finish` passent tous par sa copie. La détection de `inventory.py` reste en second barrage.

**Tech Stack:** Python, bibliothèque standard seule ; `unittest`.

**Spec:** `docs/specs/usine-fichiers-designes.md`

## Global Constraints
- Sans `specfactory.files` à la racine du projet, rien n’est copié (refus, avec la commande à lancer).
- L’évaluateur ne reçoit jamais un fichier ni une valeur : chemin, type, règle, ligne masquée.
- Aucun agent n’écrit une décision ; liste et décisions sont lues dans le projet d’origine, jamais dans une copie.
- Les règles de détection ne changent pas.
- Fonctionne sous Windows et Linux, sans paquet à installer. Commits sans co-auteur.

## Review Focus
1. Un correctif de `finish` qui modifie `specfactory.files` ou les décisions : signalé comme problème (tâche 3).
2. Un second secret de forme inconnue sur la ligne signalée (jeton GitLab) : masqué aussi (tâche 2).
3. Une exception accordée, puis le fichier change : le fichier redevient un cas (tâche 2).
4. Un motif qui sort du projet (`../`, chemin absolu) : refusé (tâche 1).
5. Une réponse illisible de l’évaluateur : « sans avis », jamais une exception (tâche 4).

---

### Task 1: La liste désignée
**Files:** créer `factory/specfactory/designation.py`, `factory/tests/test_designation.py`.

**Interfaces — Produces:** `LIST = 'specfactory.files'` ; `patterns(root) -> list[str]` (lève `describe.Refused` sans
liste, ou pour un motif absolu ou contenant `..`) ; `matches(name, patterns) -> bool` ; `propose(root) -> int`.

Motifs : une ligne par motif, `#` commente ; chemin exact ; `*` sans `/` ; `**/` tout dossier ; `dossier/` tout son
contenu.

- [ ] Essais : `matches('src/a.py', ['src/*.py'])` vrai ; `'src/x/a.py'` faux ; `['src/**/*.py']` vrai pour les deux ;
  `['src/']` vrai pour `src/x/a.bin` ; `patterns` sans fichier, avec `../x` et avec `C:/x` : `Refused` ; `propose`
  écrit les chemins exacts des fichiers source, essai, build, doc, config et `.gitignore` non secrets, et refuse
  d’écraser une liste.
- [ ] Voir les essais échouer, coder, les voir réussir (`cd factory && python -B -m unittest discover -s tests`).
- [ ] Commit.

### Task 2: Décisions, cas et masquage
**Files:** modifier `designation.py`, `inventory.py` ; essais dans `test_designation.py`.

**Interfaces — Produces:** `DECISIONS = 'specfactory.decisions.json'` ; `inventory.findings(path) -> list[(rule, line)]`
(`holds_secret` devient `bool(findings(path))`) ; `decide(root, name, allow: bool, reason: str)` qui enregistre
l’empreinte du fichier ; `masked(line: str) -> str` ; `select(root, with_docs=True, exclude=()) ->
(names: list, cases: list[dict], withheld: list)`, cas = `{path, why: 'non désigné'|'détection', rule, line, excerpt}`.

`masked` garde la ponctuation et les seuls mots de lettres (20 au plus) hors de la correspondance et hors des
chaînes entre guillemets ; tout le reste devient `‹n car.›`. La correspondance elle-même est toujours masquée.

- [ ] Essais : un fichier de code non désigné est un cas, un `.env` non désigné n’en est pas un ; un fichier désigné
  contenant `'pass' + 'word = "abcd1234"'` est un cas sans que `abcd1234` figure dans `excerpt` ; une ligne portant
  en plus un jeton `glpat-…` ne le laisse pas voir ; `decide(..., True)` le fait copier ; modifié, il redevient un
  cas ; `decide(..., False)` : ni copié ni cas, mais dans `withheld`.
- [ ] Voir échouer, coder, voir réussir, commit.

### Task 3: Une seule copie pour les trois commandes
**Files:** modifier `describe.py` (`copy`), `adopt.py`, `finish.py` (supprimer son `copy` et `--include`),
`__main__.py`, essais existants.

**Interfaces — Produces:** `designation.copy(root, target, with_docs=True, exclude=()) -> (cases, withheld)` ; les
trois rapports ont `cases` et `withheld` ; un cas sur du code (suffixe de `inventory.LANGUAGES`) est un problème.

- [ ] Essais : sans liste, les trois commandes refusent ; seul le désigné arrive à l’agent ; un correctif qui touche
  `specfactory.files` ou les décisions donne le problème « le correctif modifie les désignations » ; les essais
  existants écrivent d’abord la liste (aide `project()` des essais).
- [ ] Voir échouer, coder, voir réussir, commit.

### Task 4: L’agent évaluateur
**Files:** modifier `designation.py`, `__main__.py`, `adopt.py`, `finish.py` ; essais.

**Interfaces — Produces:** `evaluate(cases, agent, timeout) -> cases` avec `advice: 'exception'|'refus'|'sans avis'`
et `reason` ; commandes `files PROJET` (propose la liste), `cases PROJET [--evaluator CMD]` (liste et, au clavier,
demande o/n pour chaque cas), `allow PROJET CHEMIN --reason`, `deny PROJET CHEMIN --reason` ; `--evaluator` sur
`adopt` et `finish`. Réponse attendue : `- K1 [exception] raison`. `allow` ajoute aussi le chemin à la liste s’il
manque.

- [ ] Essais : la demande reçue par l’agent ne contient ni la valeur ni le corps du fichier, et il est lancé dans un
  dossier vide ; réponse illisible : « sans avis » ; l’avis seul ne change ni liste ni décisions ; sans clavier,
  `cases` ne demande rien ; la réponse « o » appelle `decide`.
- [ ] Voir échouer, coder, voir réussir, commit.

### Task 5: Documentation et essai réel
**Files:** `factory/README.md`, `CHANGELOG.md`, `docs/preuves/T161.md`.

- [ ] README : liste, décisions, cas, évaluateur, limites (masquage, même compte).
- [ ] Essai réel hors du dépôt sur une copie de `factory/` : `files`, puis `cases --evaluator "claude -p …"` ;
  attendu : `inventory.py` remonte, exception recommandée, aucun contenu envoyé hors la ligne masquée.
- [ ] Consigner la preuve, commit, relecture par Codex avant de clore T161.
