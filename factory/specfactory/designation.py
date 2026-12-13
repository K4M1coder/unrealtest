"""What an agent may receive: only the files the project designates, and no file held for a secret.

The list and the decisions belong to the project and are always read from it, never from an agent's copy.
Only the user decides: nothing here lets an agent grant itself an exception.
"""
import json
import pathlib
import re
import shutil

from . import inventory

LIST = 'specfactory.files'
DECISIONS = 'specfactory.decisions.json'
OWN = (LIST, DECISIONS)
# Words that name a secret without being one: kept so that the evaluator can tell what was seen.
KEYWORDS = {'password', 'passwd', 'secret', 'api', 'key', 'access', 'auth', 'refresh', 'token', 'bearer'}
QUOTES = re.compile(r'"[^"]*"?|\'[^\']*\'?')
# What is written after = may be a value, whatever it looks like; after : only when a name announces it, or a
# sentence would lose the words that explain it.
GIVEN = re.compile(r'(?:=|(?:user|login|pass|pwd|secret|token|key|pin|code)\w*["\']?\s*:)\s*([^\s,;]+)', re.I)
RUNS = re.compile(r'[^\s()\[\]{}:;,=<>"\'`|]+')
WORD = re.compile(r'[A-Za-zÀ-ÿ]{1,20}[.!?]?')


class Refused(Exception):
    pass


def patterns(root):
    """The designated paths of the project, one per line of its list; `#` starts a comment line."""
    listed = pathlib.Path(root) / LIST
    if not listed.is_file():
        raise Refused('aucun fichier %s : rien n’est copié. Proposez-en un avec « specfactory files PROJET », '
                      'puis relisez-le' % LIST)
    found = []
    for line in listed.read_text(encoding='utf-8-sig').splitlines():
        pattern = line.strip().replace('\\', '/')
        if not pattern or pattern.startswith('#'):
            continue
        if pattern.startswith('/') or pattern[1:2] == ':' or '..' in pattern.split('/'):
            raise Refused('%s : motif hors du projet refusé : %s' % (LIST, pattern))
        found.append(pattern)
    return found


def expression(pattern):
    """`*` stays in its folder, `**/` is any folders, `folder/` is everything under it."""
    parts = re.split(r'(\*\*/|\*\*|\*|\?)', pattern)
    means = {'**/': '(?:[^/]+/)*', '**': '.*', '*': '[^/]*', '?': '[^/]'}
    return ''.join(means.get(p, re.escape(p)) for p in parts) + ('.*' if pattern.endswith('/') else '')


def matches(name, listed):
    return any(re.fullmatch(expression(pattern), name) for pattern in listed)


def propose(root):
    """Writes a first list, one path per file, for the user to read. Returns how many."""
    root = pathlib.Path(root).resolve()
    names = []
    for entry in inventory.take(root)['files']:
        name, kind = entry['path'], entry['kind']
        text = pathlib.PurePosixPath(name).suffix.lower() in ('.md', '.txt', '.json')
        wanted = (kind in ('source', 'test', 'build', 'config') or kind == 'doc' and text
                  or pathlib.PurePosixPath(name).name == '.gitignore')
        if wanted and name not in OWN:
            names.append(name)
    try:
        with (root / LIST).open('x', encoding='utf-8', newline='\n') as stream:
            stream.write('# Fichiers que les agents peuvent recevoir. À relire avant de lancer un agent.\n')
            stream.writelines(name + '\n' for name in names)
    except FileExistsError:
        raise Refused('%s existe déjà : il n’est pas remplacé' % LIST)
    return len(names)


def decisions(root):
    stored = pathlib.Path(root) / DECISIONS
    if not stored.is_file():
        return {}
    try:
        found = json.loads(stored.read_text(encoding='utf-8-sig'))
        return {name: dict(value) for name, value in found.items()}
    except (ValueError, TypeError, AttributeError):
        raise Refused('%s illisible' % DECISIONS)


def decide(root, name, allow, reason):
    """The user's answer about one file, valid for its present content."""
    root = pathlib.Path(root).resolve()
    name = name.replace('\\', '/')
    if name in OWN or name not in {entry['path'] for entry in inventory.take(root)['files']}:
        raise Refused('ce n’est pas un fichier du projet : ' + name)
    known = decisions(root)
    known[name] = {'sha256': inventory.digest(root / name), 'allow': bool(allow), 'reason': reason}
    (root / DECISIONS).write_text(json.dumps(known, ensure_ascii=False, indent=1, sort_keys=True) + '\n',
                                  encoding='utf-8', newline='\n')
    if allow and (not (root / LIST).is_file() or not matches(name, patterns(root))):
        before = (root / LIST).read_text(encoding='utf-8-sig') if (root / LIST).is_file() else ''
        if before and not before.endswith('\n'):
            before += '\n'
        (root / LIST).write_text(before + name + '\n', encoding='utf-8', newline='\n')


def shape(run):
    return '‹%d %s›' % (len(run), 'lettres' if run.isalpha() else 'car.')


def masked(line, spans=()):
    """The line with its suspect values hidden, and anything else that could be one: in a match, a quoted text
    or a value being given only the words that name a secret are kept, elsewhere only plain words. A password made of
    one plain word written in running text would still show."""
    hidden = list(spans) + [m.span() for m in QUOTES.finditer(line)] + [m.span(1) for m in GIVEN.finditer(line)]

    def hide(found):
        run, at = found.group(), found.start()
        inside = any(a <= at < b for a, b in hidden)
        mark = len(run) <= 2 and not any(map(str.isalnum, run))
        plain = mark or (run.lower() in KEYWORDS if inside else WORD.fullmatch(run))
        return run if plain else shape(run)

    return RUNS.sub(hide, line)[:200]


def case(number, name, why, path):
    found = inventory.findings(path) if path else []
    rule, line, text, _ = found[0] if found else ('', 0, '', None)
    # Every rule that matched on that line, not only the one shown.
    spans = [span for _, number_of_line, _, span in found if number_of_line == line]
    return {'id': 'K%d' % number, 'path': name, 'kind': inventory.kind_of(name), 'why': why, 'rule': rule,
            'line': line, 'excerpt': masked(text, spans)}


def select(root, with_docs=True, exclude=()):
    """Which files travel, which raise a case, which are held back as secrets or by the user."""
    root = pathlib.Path(root).resolve()
    listed, known = patterns(root), decisions(root)
    names, cases, withheld = [], [], []
    for entry in inventory.take(root)['files']:
        name, secret = entry['path'], entry['kind'] == 'secret'
        if name in OWN or name.startswith(tuple(exclude)):
            continue
        answer = known.get(name)
        if answer and answer.get('sha256') != inventory.digest(root / name):
            answer = None
        allowed = bool(answer and answer.get('allow'))
        if answer and not allowed:
            withheld.append(name)
            continue
        designated = matches(name, listed)
        if secret and not allowed:
            withheld.append(name)
        code = pathlib.PurePosixPath(name).suffix.lower() in inventory.LANGUAGES
        if designated and secret and not allowed:
            cases.append(case(len(cases) + 1, name, 'détection', root / name))
        elif not designated and code and entry['kind'] != 'doc':
            cases.append(case(len(cases) + 1, name, 'non désigné', root / name if secret else None))
        elif designated and (with_docs or entry['kind'] != 'doc'):
            names.append(name)
    return names, cases, withheld


def copy(project, target, with_docs=True, exclude=()):
    """The agent's own copy. Returns the cases for the user and the files held back."""
    root = pathlib.Path(project).resolve()
    names, cases, withheld = select(root, with_docs, exclude)
    target.mkdir(parents=True, exist_ok=True)
    for name in names:
        (target / name).parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(root / name, target / name)
    return cases, withheld


def problems(cases):
    """A case about code fails the run: what the agents wrote does not cover the whole project."""
    return ['%s : code écarté de la copie (%s)' % (c['path'], c['why']) for c in cases
            if pathlib.PurePosixPath(c['path']).suffix.lower() in inventory.LANGUAGES]
