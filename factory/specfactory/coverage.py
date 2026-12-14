"""Steps 5 and 6: which code no specification covers, and which checked tasks are not proven."""
import pathlib
import re
import subprocess

from . import inventory

TOKEN = re.compile(r'[\w.\-/\\]+')
TASK = re.compile(r'^\s*- \[([ xX])\] (T\d+)\b(.*)$', re.M)


def tokens(text):
    """Words that may be paths, with `/` whatever the writer's system, without the punctuation around them."""
    return [t.replace('\\', '/').rstrip('./') for t in TOKEN.findall(text)]


def looks_like_path(token):
    suffix = pathlib.PurePosixPath(token).suffix.lower()
    if suffix not in inventory.LANGUAGES and suffix not in inventory.CONFIG:
        return False
    # « Node.js », « Vue.js » : a capitalised .js without a folder names a library, not a file.
    return '/' in token or not (suffix == '.js' and token[0].isupper())


def verification(root, command, timeout):
    """None if the project's own check passes. The command comes from the operator, never from the project."""
    if not command:
        return 'aucune vérification lancée'
    try:
        # The current folder is the project's: cmd.exe must not find the command there (write .\\name for that).
        code = subprocess.run(command, cwd=root, shell=True, capture_output=True, timeout=timeout,
                              env=inventory.environment()).returncode
    except subprocess.TimeoutExpired:
        return 'vérification trop longue (%d s)' % timeout
    return 'vérification en échec (code %d)' % code if code else None


def check(root, verify=None, timeout=1800, specs=None):
    """`specs` holds the feature folders when they are not (yet) in the project."""
    root = pathlib.Path(root).resolve()
    kinds = {f['path']: f['kind'] for f in inventory.take(root)['files']}
    features, covered, claimed = {}, set(), []
    specs = pathlib.Path(specs).resolve() if specs else root / 'specs'
    documents = {}
    if specs == root / 'specs':
        for path in sorted(kinds):
            if path.startswith('specs/') and path.endswith('.md') and path.count('/') >= 2:
                documents.setdefault(path.split('/')[1], []).append(root / path)
    elif specs.is_dir():
        for path in sorted(specs.rglob('*.md')):
            if path.parent != specs:
                documents.setdefault(path.relative_to(specs).parts[0], []).append(path)
    for name in sorted(documents):
        cited = set()
        for document in documents[name]:
            text = document.read_text(encoding='utf-8-sig', errors='replace')
            cited.update(t for t in tokens(text) if t in kinds)
        features[name] = {kind: sorted(p for p in cited if kinds[p] == kind) for kind in ('source', 'test')}
        covered.update(cited)
        tasks = specs / name / 'tasks.md'
        if tasks in documents[name]:
            text = tasks.read_text(encoding='utf-8-sig', errors='replace')
            claimed += [(name, ident, rest) for mark, ident, rest in TASK.findall(text) if mark != ' ']

    # A file may be named without its folder: such a name is missing only if no file of the project bears it.
    bare = {pathlib.PurePosixPath(p).name for p in kinds}
    refused = verification(root, verify, timeout) if claimed else None
    problems = []
    for name, ident, rest in claimed:
        where = '%s %s : ' % (name, ident)
        named = [t for t in tokens(rest) if t in kinds or looks_like_path(t)]
        missing = [t for t in named if t not in kinds and ('/' in t or t not in bare)]
        problems += [where + 'fichier absent ' + t for t in missing]
        if not named:
            problems.append(where + 'cochée sans fichier')
        elif not missing and refused:
            problems.append(where + refused)
    uncovered = sorted(p for p, kind in kinds.items() if kind in ('source', 'test') and p not in covered)
    return {'version': 1, 'features': features, 'uncovered': uncovered, 'problems': problems}
