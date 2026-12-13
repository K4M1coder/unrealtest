"""Put Spec Kit in a project without ever replacing one of its files.

Spec Kit is first set up in an empty folder of our own; only files the project does not have are then copied,
and their fingerprints are recorded so that uninstalling removes exactly those, if nobody changed them. The
record is kept outside the project: a project must not be able to tell us what to delete.
"""
import hashlib
import json
import os
import pathlib
import shutil
import subprocess
import tempfile
import uuid

from .inventory import digest, executable



# Written in the project: a folder put later at the same place does not carry it.
MARKER = '.specify/specfactory.id'


class Refused(Exception):
    pass


def spec_kit(integration):
    """Sets up Spec Kit, through its own command, in the folder it is given."""
    def run(folder):
        command = executable('specify')
        if not command:
            raise Refused('la commande specify (Spec Kit) est introuvable')
        done = subprocess.run([command, 'init', str(folder), '--integration', integration,
                               '--script', 'ps' if os.name == 'nt' else 'sh', '--ignore-agent-tools'],
                              capture_output=True, stdin=subprocess.DEVNULL, timeout=600,
                              env=dict(os.environ, PYTHONIOENCODING='utf-8'))
        if done.returncode:
            raise Refused('specify init a échoué : ' + (done.stdout + done.stderr).decode('utf-8', 'replace')[-800:])
    return run


def inside(root, name):
    """The path `name` of the project, or None if it would lead outside, through `..`, a link or a junction."""
    path = root / name
    return path if path.resolve() == path and path.is_relative_to(root) else None


def record(root):
    state = os.environ.get('SPECFACTORY_STATE') or pathlib.Path.home() / '.specfactory'
    return pathlib.Path(state) / (hashlib.sha256(os.path.normcase(str(root)).encode()).hexdigest() + '.json')


def identity(root):
    """Tells this folder from another one put later at the same path."""
    stat = os.stat(root)
    return [stat.st_dev, stat.st_ino, getattr(stat, 'st_birthtime_ns', None)]


def mark(root):
    """The identifier of this installation, or None."""
    path = inside(root, MARKER)
    return path.read_text(encoding='utf-8', errors='replace').strip() if path and path.is_file() else None


def marked(root, files):
    """Records the installation under its identifier, then writes it in the project: nothing is added to a
    project whose installation cannot be recorded."""
    path = inside(root, MARKER)
    if not path:
        raise Refused('%s mènerait hors du projet : rien n’est installé' % MARKER)
    ident = mark(root) or uuid.uuid4().hex
    # An identifier the project already had is used, and stays its own: only one we wrote is ours to remove.
    made = not path.is_file() or (mark(root) == stored(root).get('marker') and stored(root).get('made', False))
    save(root, files, ident, made)
    if not path.is_file():
        path.parent.mkdir(parents=True, exist_ok=True)
        with path.open('x', encoding='utf-8', newline='\n') as stream:
            stream.write(ident + '\n')


def stored(root):
    path = record(root)
    return json.loads(path.read_text(encoding='utf-8')) if path.is_file() else {}


def recorded(root):
    path = record(root)
    if not path.is_file() or not root.is_dir():
        return {}
    held = json.loads(path.read_text(encoding='utf-8'))
    ours = held.get('folder') == identity(root) and held.get('marker') == mark(root)
    return dict(held.get('files', {})) if ours else {}


def save(root, files, ident=None, made=None):
    path = record(root)
    path.parent.mkdir(parents=True, exist_ok=True)
    # Written aside then renamed: an interruption never leaves half a record.
    part = path.with_name(path.name + '.part')
    held = {'project': str(root), 'folder': identity(root), 'marker': ident or mark(root), 'files': files,
            'made': stored(root).get('made', False) if made is None else made}
    part.write_text(json.dumps(held, indent=1, sort_keys=True) + '\n', encoding='utf-8')
    part.replace(path)


def install(project, mode, prepare):
    root = pathlib.Path(project).resolve()
    if mode == 'adopt' and not root.is_dir():
        raise Refused('projet introuvable : %s' % root)
    if mode == 'new' and root.exists() and (not root.is_dir() or any(root.iterdir())):
        raise Refused('un projet neuf demande un dossier vide ou absent : %s' % root)

    added, kept = [], []
    with tempfile.TemporaryDirectory() as temporary:
        kit = pathlib.Path(temporary).resolve() / 'kit'
        prepare(kit)
        root.mkdir(parents=True, exist_ok=True)
        files = recorded(root)
        marked(root, files)
        for source in sorted(p for p in kit.rglob('*') if p.is_file()):
            name = source.relative_to(kit).as_posix()
            if name.split('/')[0] == '.git':
                continue
            target = inside(root, name)
            blocked = not target or target.exists() or any(
                parent.is_file() for parent in target.parents if parent.is_relative_to(root))
            if blocked:
                # What we added earlier and is still as we wrote it stays ours, and needs no mention.
                if not (target and target.is_file() and files.get(name) == digest(target)):
                    kept.append(name)
                continue
            # Recorded before it is written: whatever stops us, no file of ours is left unknown to uninstall.
            files[name] = digest(source)
            save(root, files)
            target.parent.mkdir(parents=True, exist_ok=True)
            with source.open('rb') as read, target.open('xb') as write:   # 'x': never over an existing file
                shutil.copyfileobj(read, write)
            added.append(name)
        save(root, files)
    return {'added': added, 'kept': kept}


def uninstall(project):
    root = pathlib.Path(project).resolve()
    removed, kept = [], {}
    for name, fingerprint in sorted(recorded(root).items()):
        path = inside(root, name)
        if not path or not path.is_file():
            continue
        if digest(path) != fingerprint:
            kept[name] = fingerprint
            continue
        # Moved aside, then read again: what another program wrote meanwhile is not lost.
        aside = path.with_name(path.name + '.specfactory-removing')
        if aside.exists():
            kept[name] = fingerprint
            continue
        path.rename(aside)
        if digest(aside) != fingerprint:
            if not path.exists():
                aside.rename(path)
            kept[name] = fingerprint
            continue
        aside.unlink()
        removed.append(name)
        for parent in path.parents:
            if parent == root or not parent.is_relative_to(root) or any(parent.iterdir()):
                break
            parent.rmdir()
    if kept:
        save(root, kept)
    else:
        held, marker = stored(root), inside(root, MARKER)
        if held.get('made') and held.get('marker') == mark(root) and marker and marker.is_file():
            marker.unlink()
            if marker.parent != root and not any(marker.parent.iterdir()):
                marker.parent.rmdir()
        record(root).unlink(missing_ok=True)
    return {'removed': removed, 'kept': sorted(kept)}
