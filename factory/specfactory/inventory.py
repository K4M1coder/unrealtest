"""Step 1: what a project is made of. Deterministic and read-only: no time stamps, nothing written."""
import collections
import hashlib
import json
import os
import pathlib
import re
import subprocess

# Folders that are fetched or generated, for projects that have no Git to say so.
SKIPPED = {'.git', 'node_modules', '.venv', 'venv', '__pycache__', 'dist', 'build', 'target', 'bin', 'obj',
           'Binaries', 'Intermediate', 'Saved', 'DerivedDataCache'}
LANGUAGES = {'.py': 'Python', '.js': 'JavaScript', '.ts': 'TypeScript', '.tsx': 'TypeScript', '.jsx': 'JavaScript',
             '.c': 'C', '.h': 'C++', '.cpp': 'C++', '.hpp': 'C++', '.cs': 'C#', '.java': 'Java', '.go': 'Go',
             '.rs': 'Rust', '.php': 'PHP', '.rb': 'Ruby', '.swift': 'Swift', '.kt': 'Kotlin', '.sh': 'Shell',
             '.ps1': 'PowerShell', '.sql': 'SQL', '.html': 'HTML', '.css': 'CSS', '.md': 'Markdown', '.hlsl': 'HLSL'}
BUILD_FILES = {'package.json', 'pyproject.toml', 'setup.py', 'Makefile', 'CMakeLists.txt', 'Cargo.toml', 'go.mod',
               'pom.xml', 'build.gradle', 'composer.json', 'Gemfile', 'Dockerfile'}
CONFIG = {'.json', '.yml', '.yaml', '.toml', '.ini', '.cfg', '.xml'}
SECRET_NAMES = {'.env', 'id_rsa', 'id_ed25519', 'credentials.json', '.netrc', '.npmrc', '.pypirc', 'auth.json', '.htpasswd'}
SECRET_SUFFIXES = {'.pem', '.key', '.pfx', '.p12', '.env', '.keystore', '.jks', '.kdbx', '.tfvars', '.tfstate'}
SECRET_STEMS = re.compile(r'(secrets?|credentials?|passwords?|passwd|git-credentials|local_settings)($|[._-])')
# What keys and tokens look like inside a file that does not say so by its name.
SECRET_CONTENT = re.compile(rb'-----BEGIN [A-Z ]{0,40}PRIVATE KEY-----|\bAKIA[0-9A-Z]{16}\b|\bgh[pousr]_[A-Za-z0-9]{36}'
                            rb'|\bgl(?:pat|dt|rt|ptt)-[A-Za-z0-9_-]{20,}'
                            rb'|\bsk-[A-Za-z0-9_-]{32,}|\bxox[abprs]-[A-Za-z0-9-]{20,}|\bAIza[0-9A-Za-z_-]{35}')
# And a password or a key given a written value: quoted anywhere, bare on its own line in a settings file.
# Repetitions are bounded where an open one would search again and again: the files are not trusted, and a
# trap could make the search last for hours. A value is told by its first characters, however long it is.
NAMED = rb'(?:password|passwd|secret|api[_-]?key|access[_-]?key|(?:auth|access|refresh)[_-]?token)[A-Za-z0-9_]{0,200}'
QUOTED = re.compile(NAMED + rb'["\']?\s{0,16}(?::=|=>|=|:)\s{0,16}["\'][^"\'\s${}<>%]{4}', re.IGNORECASE)
BARE = re.compile(rb'^[ \t-]{0,32}[A-Za-z0-9_.-]{0,64}?' + NAMED
                  + rb'[ \t]{0,16}[=:][ \t]{0,16}[^"\'\s${}<>%#\[][^\s]{3}', re.IGNORECASE | re.MULTILINE)
# An address that carries the password of its user, as a database is often given.
ADDRESS = re.compile(rb'[A-Za-z][A-Za-z0-9+.-]{1,30}://[^/\s:@"\'${}]{0,128}:[^/\s@"\'${}<>]{4,}@')
# A token sent with a request: the word Bearer followed by a written value.
BEARER = re.compile(rb'\bBearer[ \t]{1,8}[A-Za-z0-9._~+/=-]{8}')
SETTINGS = {'.yml', '.yaml', '.toml', '.ini', '.cfg'}


def executable(name):
    """A tool of this machine, by its full path. Windows also looks in the current folder for a bare name, and
    that folder may be a project nobody trusts: it, and relative entries of PATH, are passed over."""
    here = pathlib.Path.cwd().resolve()
    endings = os.environ.get('PATHEXT', '.EXE;.BAT;.CMD').split(os.pathsep) if os.name == 'nt' else ['']
    for folder in os.environ.get('PATH', '').split(os.pathsep):
        if not os.path.isabs(folder) or pathlib.Path(folder).resolve() == here:
            continue
        for ending in endings:
            found = os.path.join(folder, name + ending)
            if os.path.isfile(found) and os.access(found, os.X_OK):
                return found
    return None


# Variables a command started for an untrusted project may inherit (white list, compared in upper case).
# Anything else, secrets and OP_* included, is left out.
ALLOWED_ENVIRONMENT = frozenset('''
    PATH PATHEXT SYSTEMROOT SYSTEMDRIVE WINDIR COMSPEC OS PROCESSOR_ARCHITECTURE NUMBER_OF_PROCESSORS
    HOME USERPROFILE HOMEDRIVE HOMEPATH APPDATA LOCALAPPDATA PROGRAMDATA PROGRAMFILES PROGRAMFILES(X86)
    PROGRAMW6432 COMMONPROGRAMFILES USERNAME USER LOGNAME SHELL TERM LANG LANGUAGE LC_ALL LC_CTYPE TZ
    TEMP TMP TMPDIR PYTHONIOENCODING PYTHONUTF8 XDG_CONFIG_HOME XDG_DATA_HOME XDG_CACHE_HOME
'''.split())


def environment():
    """What a command started for a project inherits: only variables of a white list (no secret, no key of the
    operator's secret store 1Password), and no search of the current folder for programs on Windows."""
    env = {k: v for k, v in os.environ.items() if k.upper() in ALLOWED_ENVIRONMENT}
    env['NoDefaultCurrentDirectoryInExePath'] = '1'
    # Without the token, `op` would turn to the desktop application and ask the operator to unlock it.
    env['OP_BIOMETRIC_UNLOCK_ENABLED'] = 'false'
    return env


def git(root, *args):
    """Git on a project that is not trusted: its settings can name commands for Git to run."""
    env = {k: v for k, v in os.environ.items() if not k.startswith('GIT_')}
    # An empty whitelist beats any protocol.<name>.allow the repository sets; a partial clone could otherwise fetch
    # a missing object through a command it names.
    env.update(GIT_CONFIG_NOSYSTEM='1', GIT_CONFIG_GLOBAL=os.devnull, GIT_OPTIONAL_LOCKS='0',
               GIT_ALLOW_PROTOCOL='', GIT_NO_LAZY_FETCH='1')
    safe = ['-c', 'core.fsmonitor=false', '-c', 'core.untrackedCache=false', '-c', 'core.hooksPath=' + os.devnull,
            '-c', 'protocol.allow=never']
    command = executable('git')
    if not command:
        raise FileNotFoundError('git est introuvable')
    return subprocess.run([command, *safe, '-C', str(root), *args], capture_output=True, env=env)


def listed(root):
    """Files of the project: what Git tracks or would track, else everything outside the usual fetched folders."""
    # Without a history there is nothing to ask Git, which the machine may not have.
    tracked = (git(root, 'ls-files', '-z', '--cached', '--others', '--exclude-standard')
               if (root / '.git').exists() else None)
    if tracked and tracked.returncode == 0:
        paths = [root / name for name in tracked.stdout.decode('utf-8', 'surrogateescape').split('\0') if name]
    else:
        paths = root.rglob('*')
    for path in paths:
        relative = path.relative_to(root)
        if SKIPPED.intersection(relative.parts[:-1]) or path.is_symlink() or not path.is_file():
            continue
        # A link or a junction on the way could lead out of the project: nothing outside it is read.
        if path.resolve().is_relative_to(root):
            yield relative.as_posix(), path


def kind_of(name):
    path = pathlib.PurePosixPath(name)
    low = path.name.lower()
    if (low in SECRET_NAMES or path.suffix.lower() in SECRET_SUFFIXES or low.startswith('.env.')
            or SECRET_STEMS.match(low.lstrip('.'))):
        return 'secret'
    if path.name in BUILD_FILES or path.suffix in ('.uproject', '.sln', '.csproj'):
        return 'build'
    if path.suffix.lower() == '.md' or 'docs' in path.parts[:-1]:
        return 'doc'
    if path.suffix.lower() in LANGUAGES:
        folders = {part.lower() for part in path.parts[:-1]}
        stem = path.stem.lower()
        tested = folders & {'test', 'tests', '__tests__', 'spec'} or stem.startswith('test_') or stem.endswith(('_test', 'tests', '.test', '.spec'))
        return 'test' if tested else 'source'
    return 'config' if path.suffix.lower() in CONFIG else 'other'


def digest(path):
    value = hashlib.sha256()
    with path.open('rb') as stream:
        for block in iter(lambda: stream.read(1 << 20), b''):
            value.update(block)
    return value.hexdigest()


def rules_for(path):
    named = [('clé ou jeton', SECRET_CONTENT), ('valeur entre guillemets', QUOTED),
             ('adresse avec mot de passe', ADDRESS), ('jeton Bearer', BEARER)]
    return named + ([('valeur nue', BARE)] if path.suffix.lower() in SETTINGS else [])


def findings(path):
    """Where a file looks secret: (rule, line number). Empty when only its name does. No text of the file."""
    data = path.read_bytes()
    return sorted({(rule, data.count(b'\n', 0, match.start()) + 1)
                   for rule, pattern in rules_for(path) for match in pattern.finditer(data)},
                  key=lambda item: (item[1], item[0]))


def holds_secret(path):
    wanted = [pattern for _, pattern in rules_for(path)]
    tail = b''
    with path.open('rb') as stream:
        for block in iter(lambda: stream.read(1 << 20), b''):
            # The end of the previous block is read again: a key may lie astride two of them.
            if any(pattern.search(tail + block) for pattern in wanted):
                return True
            tail = block[-256:]
    return False


def commands_of(name, path):
    """Build and test commands a file declares; they are reported, never run."""
    base = pathlib.PurePosixPath(name).name
    if base == 'package.json':
        try:
            scripts = json.loads(path.read_text(encoding='utf-8-sig')).get('scripts', {})
        except (ValueError, AttributeError, OSError):
            return []
        if not isinstance(scripts, dict):
            return []
        return [{'kind': kind, 'command': 'npm run ' + kind, 'source': name} for kind in ('build', 'test') if kind in scripts]
    known = {'Cargo.toml': ('cargo build', 'cargo test'), 'go.mod': ('go build ./...', 'go test ./...')}
    if base not in known:
        return []
    return [{'kind': kind, 'command': command, 'source': name} for kind, command in zip(('build', 'test'), known[base])]


def take(root):
    root = pathlib.Path(root).resolve()
    if not root.is_dir():
        raise NotADirectoryError(str(root))
    files, commands, summary = [], [], collections.Counter()
    for name, path in sorted(listed(root)):
        kind = kind_of(name)
        if kind != 'secret' and holds_secret(path):
            kind = 'secret'
        language = None if kind == 'secret' else LANGUAGES.get(path.suffix.lower())
        files.append({'path': name, 'kind': kind, 'language': language, 'bytes': path.stat().st_size,
                      'sha256': None if kind == 'secret' else digest(path)})
        if kind == 'build':
            commands += commands_of(name, path)
        if language:
            summary[language] += 1
    head = git(root, 'rev-parse', 'HEAD') if (root / '.git').exists() else None
    return {'version': 1,
            'revision': head.stdout.decode().strip() if head and head.returncode == 0 else None,
            'speckit': (root / '.specify').is_dir(),
            'summary': dict(sorted(summary.items())),
            'commands': commands,
            'files': files}
