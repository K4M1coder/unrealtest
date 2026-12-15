"""The engineering rules a treated project follows: written into it, and checked where a program can."""
import pathlib
import re

from . import coverage, inventory
from .describe import Refused
from .install import inside

PLACE = '.specify/memory/engineering.md'
TEXT = '''# Règles d’ingénierie

| Règle | Ce qu’elle demande | Contrôle |
|---|---|---|
| SDD | une spécification avec ses critères d’acceptation avant le code | `rules check` |
| TDD | l’essai avant le code, commités ensemble | `rules check` (un essai change avec le code) |
| SMART | une tâche précise et mesurable, datée par son commit | `rules check` (identifiant et fichier nommés) |
| PDCA | prévoir, faire, vérifier, corriger : une tâche cochée a sa preuve | `specfactory check` |
| DDD | le vocabulaire du domaine dans le code, les règles métier à part | relecture d’un autre agent |
| SOLID | une responsabilité par module, dépendre d’abstractions utiles | relecture d’un autre agent |
| KISS | la solution la plus simple qui répond au besoin | relecture d’un autre agent |
| DRY | une connaissance, un seul endroit | relecture d’un autre agent |

Un programme voit qu’un essai accompagne le code, pas qu’il a été écrit avant ni qu’il est bon : la relecture
le juge aussi.
'''
# Commit types that change behaviour.
BEHAVIOUR = re.compile(r'(feat|fix|perf|refactor)(\([^)]*\))?!?:')
ACCEPTANCE = re.compile(r'^#+ .*(acceptation|acceptance|success criteria|critères de succès)', re.I | re.M)


def start(project):
    root = pathlib.Path(project).resolve()
    path = inside(root, PLACE)
    if not path:
        raise Refused('%s mène hors du projet' % PLACE)
    if path.exists():
        raise Refused('%s existe déjà' % PLACE)
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open('x', encoding='utf-8', newline='\n') as out:
        out.write(TEXT)
    return path


def specifications(root):
    folders = sorted(p for p in (root / 'specs').glob('*') if p.is_dir())
    problems = [] if folders else ['aucune spécification dans specs/']
    for folder in folders:
        name = folder.name
        spec, tasks = folder / 'spec.md', folder / 'tasks.md'
        if not spec.is_file():
            problems.append(name + ' : spec.md absent')
        elif not ACCEPTANCE.search(spec.read_text(encoding='utf-8-sig', errors='replace')):
            problems.append(name + ' : aucun critère d’acceptation')
        if not tasks.is_file():
            problems.append(name + ' : tasks.md absent')
            continue
        for _, ident, rest in coverage.TASK.findall(tasks.read_text(encoding='utf-8-sig', errors='replace')):
            if not any(coverage.looks_like_path(token) for token in coverage.tokens(rest)):
                problems.append('%s %s : aucun fichier nommé, donc rien de mesurable' % (name, ident))
    return problems


def tasks(root):
    return {ident for path in root.glob('specs/*/tasks.md')
            for _, ident, _ in coverage.TASK.findall(path.read_text(encoding='utf-8-sig', errors='replace'))}


def commits(root, since):
    # Unescaped names (an accent would hide a file), and what was done to each: a removed test proves nothing.
    # Only what is under the project, named from it: it may be one folder of a repository. A file moved as it is
    # keeps both its names on the line.
    # Showing a signature would run the program the repository names to check it.
    done = inventory.git(root, '-c', 'core.quotepath=false', '-c', 'log.showSignature=false', 'log',
                         '--no-show-signature', '--reverse', '--no-merges', '--full-history',
                         '--relative', '--find-renames=100%', '--name-status', '--format=%x01%h%x09%s',
                         '%s..HEAD' % since, '--', '.')
    if done.returncode:
        raise Refused('historique illisible depuis %s' % since)
    problems, known = [], tasks(root)
    for entry in done.stdout.decode('utf-8', 'replace').split('\x01')[1:]:
        head, *files = [line for line in entry.split('\n') if line]
        short, subject = head.split('\t', 1)
        if not BEHAVIOUR.match(subject):
            continue
        cited = re.findall(r'\bT\d{3,}\b', subject)
        if not cited:
            problems.append('%s : aucune tâche citée' % short)
        problems += ['%s : tâche inconnue %s' % (short, ident) for ident in cited if ident not in known]
        changes = [line.split('\t') for line in files]
        if any(inventory.kind_of(name) == 'source' for _, *names in changes for name in names) and not any(
                inventory.kind_of(names[-1]) == 'test' and done_to[0] not in 'DR' for done_to, *names in changes):
            problems.append('%s : code sans essai' % short)
    return problems


def check(project, since=None):
    """What a program can see is wrong. `since` is the revision the rules apply from."""
    root = pathlib.Path(project).resolve()
    if since and since.startswith('-'):
        raise Refused('révision refusée')
    return specifications(root) + (commits(root, since) if since else [])
