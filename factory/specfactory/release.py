"""Keep a Changelog and Semantic Versioning for a project: start them, check them, release a version."""
import datetime
import pathlib
import re

from .describe import Refused
from .install import inside

UNRELEASED = ('Unreleased', 'Non publié')
# What each heading of Keep a Changelog, in English or French, is worth: 2 breaks, 1 adds, 0 repairs.
HEADINGS = {'Removed': 2, 'Supprimé': 2, 'Added': 1, 'Ajouté': 1, 'Changed': 1, 'Modifié': 1, 'Deprecated': 1,
            'Déprécié': 1, 'Fixed': 0, 'Corrigé': 0, 'Security': 0, 'Sécurité': 0}
SECTION = re.compile(r'^## +\[?([^\]\n]+?)\]?(?: +- +(\S+)(?: +\[YANKED\])?)? *$', re.M)
# A line meant as a section title: one that SECTION does not read would be passed over.
TITLE = re.compile(r'^ {0,3}##(?!#).*$', re.M)
VERSION = re.compile(r'(0|[1-9]\d*)\.(0|[1-9]\d*)\.(0|[1-9]\d*)')
START = '''# Changelog

Format [Keep a Changelog](https://keepachangelog.com/fr/), versions [SemVer](https://semver.org/lang/fr/).

## [Unreleased]
'''


def place(project, name):
    root = pathlib.Path(project).resolve()
    path = inside(root, name)
    if not path:
        raise Refused('%s mène hors du projet' % name)
    return path


def read(path):
    return path.read_text(encoding='utf-8-sig', errors='replace') if path.is_file() else None


def sections(text):
    """(title, date, body) of each « ## » section."""
    found = list(SECTION.finditer(text))
    ends = [m.start() for m in found[1:]] + [len(text)]
    return [(m.group(1), m.group(2), text[m.end():end]) for m, end in zip(found, ends)]


def check(project):
    text = read(place(project, 'CHANGELOG.md'))
    if text is None:
        return ['CHANGELOG.md absent']
    problems, released = [], []
    parts = sections(text)
    if not parts or parts[0][0] not in UNRELEASED:
        problems.append('section « Unreleased » absente')
    if sum(title in UNRELEASED for title, _, _ in parts) > 1:
        problems.append('plusieurs sections non publiées')
    problems += ['titre de section illisible : ' + line.strip() for line in TITLE.findall(text)
                 if not SECTION.match(line)]
    for title, date, body in parts:
        problems += ['rubrique inconnue : ' + h for h in re.findall(r'^### +(.+?) *$', body, re.M) if h not in HEADINGS]
        if title in UNRELEASED:
            continue
        number = VERSION.fullmatch(title)
        if not number:
            problems.append('version non sémantique : ' + title)
            continue
        try:
            datetime.date.fromisoformat(date or '')
        except ValueError:
            problems.append('date absente ou fausse : ' + title)
        order = tuple(map(int, number.groups()))
        if released and order >= released[-1][0]:
            problems.append('versions dans le désordre : ' + title)
        released.append((order, title))
    stated = read(place(project, 'VERSION'))
    if stated is not None and released and stated.strip() != released[0][1]:
        problems.append('VERSION (%s) ne correspond pas au changelog (%s)' % (stated.strip(), released[0][1]))
    elif stated is not None and not released and not VERSION.fullmatch(stated.strip()):
        problems.append('VERSION non sémantique : ' + stated.strip())
    return problems


def start(project):
    path = place(project, 'CHANGELOG.md')
    if path.exists():
        raise Refused('un CHANGELOG.md existe déjà')
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open('x', encoding='utf-8', newline='\n') as out:
        out.write(START)


def release(project, today=None):
    """Turns the unreleased section into the next version, whose number follows from what it lists."""
    problems = check(project)
    if problems:
        raise Refused(' ; '.join(problems))
    path = place(project, 'CHANGELOG.md')
    text = read(path)
    (title, _, body), *older = sections(text)
    weights = [HEADINGS[h] for h in re.findall(r'^### +(.+?) *$', body, re.M)]
    if not weights or not re.search(r'^\s*[-*] +\S', body, re.M):
        raise Refused('rien à publier')
    # Without a released section, the number the project already states is the one to follow.
    last = older[0][0] if older else (read(place(project, 'VERSION')) or '0.0.0').strip()
    major, minor, patch = map(int, last.split('.'))
    weight = max(weights)
    if weight == 2 and major:
        number = (major + 1, 0, 0)
    elif weight:
        number = (major, minor + 1, 0)
    else:
        number = (major, minor, patch + 1)
    version = '%d.%d.%d' % number
    heading = SECTION.search(text)
    dated = '\n\n## [%s] - %s' % (version, (today or datetime.date.today()).isoformat())
    path.write_text(text[:heading.end()] + dated + text[heading.end():], encoding='utf-8', newline='\n')
    place(project, 'VERSION').write_text(version + '\n', encoding='utf-8', newline='\n')
    return version
