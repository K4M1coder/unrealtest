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

from .inventory import digest, executable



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


def recorded(root):
    path = record(root)
    if not path.is_file() or not root.is_dir():
        return {}
    held = json.loads(path.read_text(encoding='utf-8'))
    return dict(held.get('files', {})) if held.get('folder') == identity(root) else {}


def save(root, files):
    path = record(root)
    path.parent.mkdir(parents=True, exist_ok=True)
    # Written aside then renamed: an interruption never leaves half a record.
    part = path.with_name(path.name + '.part')
    part.write_text(json.dumps({'project': str(root), 'folder': identity(root), 'files': files}, indent=1, sort_keys=True) + '\n',
                    encoding='utf-8')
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
        path.unlink()
        removed.append(name)
        for parent in path.parents:
            if parent == root or not parent.is_relative_to(root) or any(parent.iterdir()):
                break
            parent.rmdir()
    if kept:
        save(root, kept)
    else:
        record(root).unlink(missing_ok=True)
    return {'removed': removed, 'kept': sorted(kept)}
