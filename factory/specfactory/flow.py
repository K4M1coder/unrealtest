"""One branch and one worktree per agent: work side by side, then rebase, check and merge.

The merge is a fast forward of the base branch, made only if the project's own check passes on the rebased work.
Nothing that is not committed is ever thrown away. Unlike the other commands, this one writes in the project's
repository, and checking out runs the filters its settings declare: use it on a repository you trust.
"""
import pathlib
import re

from . import coverage, inventory
from .describe import Refused

NAME = re.compile(r'[A-Za-z0-9][A-Za-z0-9_-]{0,60}')


def git(root, *args):
    done = inventory.git(root, '-c', 'commit.gpgsign=false', *args)
    if done.returncode:
        raise Refused('git %s : %s' % (args[0], done.stderr.decode('utf-8', 'replace').strip()[-400:]))
    return done.stdout.decode('utf-8', 'replace').strip()


def identity(root):
    """A committer for the rebase when the repository names none: the personal settings are not read."""
    if inventory.git(root, 'config', 'user.email').returncode == 0:
        return []
    return ['-c', 'user.name=specfactory', '-c', 'user.email=specfactory@localhost']


def place(project, agent, task):
    for name in (agent, task):
        if not NAME.fullmatch(name):
            raise Refused('nom refusé : %r (lettres, chiffres, « - » et « _ »)' % name)
    root = pathlib.Path(project).resolve()
    return root, 'agent/%s/%s' % (agent, task), root.parent / (root.name + '.agents') / ('%s-%s' % (agent, task))


def base_of(root, base):
    return base or git(root, 'symbolic-ref', '--short', 'HEAD')


def start(project, agent, task, base=None):
    root, branch, folder = place(project, agent, task)
    taken = git(root, 'for-each-ref', '--format=%(refname:short)', 'refs/heads/agent/*/' + task)
    if taken:
        raise Refused('la tâche %s est déjà prise : %s' % (task, taken))
    git(root, 'worktree', 'add', '-q', '-b', branch, str(folder), base_of(root, base))
    return folder


def finish(project, agent, task, verify, timeout=1800, base=None):
    root, branch, folder = place(project, agent, task)
    if not folder.is_dir():
        raise Refused('aucun travail ouvert : %s' % folder)
    if not verify:
        raise Refused('aucune vérification donnée : rien n’est fusionné')
    base = base_of(root, base)
    if git(folder, 'status', '--porcelain'):
        raise Refused('travail non commité dans %s' % folder)
    if git(root, 'symbolic-ref', '--short', 'HEAD') != base or git(root, 'status', '--porcelain', '--untracked-files=no'):
        raise Refused('le dossier principal doit être sur %s, sans modification en cours' % base)

    done = inventory.git(folder, *identity(folder), '-c', 'commit.gpgsign=false', 'rebase', base)
    if done.returncode:
        inventory.git(folder, 'rebase', '--abort')
        raise Refused('conflit avec %s : à résoudre dans %s' % (base, folder))
    checked = git(folder, 'rev-parse', 'HEAD')
    failed = coverage.verification(folder, verify, timeout)
    if failed:
        raise Refused(failed)
    # What is merged is what was checked, whatever the check itself may have committed.
    git(root, 'merge', '-q', '--ff-only', checked)
    git(root, 'worktree', 'remove', '--force', str(folder))
    git(root, 'branch', '-q', '-D', branch)
    return {'merged': checked, 'into': base}
