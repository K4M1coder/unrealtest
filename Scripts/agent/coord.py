"""Lets several agents work on the project at once, and lets one take over from another that stopped.

A claim is a file in the shared Git directory, so every worktree sees it. It expires when its holder
stops giving a sign of life: a crashed or out-of-credit agent blocks nobody for long, and its notes stay.

  coord.py claim editor|build|task:T076|asset:/Game/Path --agent NAME [--ttl MINUTES]
  coord.py beat --agent NAME                  renews everything NAME holds
  coord.py note T076 "where I am, what is next" --agent NAME
  coord.py release RESOURCE --agent NAME
  coord.py status                             who holds what, and what is abandoned
  coord.py handoff T076                       all a successor needs
  coord.py guard editor                       fails if someone else holds it (used by the scripts)

NAME can also come from the AGENT_NAME environment variable.
"""
import argparse
import json
import os
import re
import subprocess
import sys
import time

DEFAULT_TTL = 45  # minutes


def folder():
    path = os.environ.get('AGENT_COORD_DIR')
    if not path:
        here = os.path.dirname(os.path.abspath(__file__))
        common = subprocess.check_output(['git', '-C', here, 'rev-parse', '--git-common-dir'], text=True).strip()
        path = os.path.join(os.path.normpath(os.path.join(here, common)), 'agents')
    os.makedirs(path, exist_ok=True)
    return path


def _file(resource, suffix='.lock'):
    return os.path.join(folder(), re.sub(r'[^\w-]+', '_', resource) + suffix)


def _read(path):
    try:
        with open(path, encoding='utf-8') as f:
            return json.load(f)
    except (OSError, ValueError):
        return None


def _write(path, data, mode='w'):
    with open(path, mode, encoding='utf-8') as f:
        json.dump(data, f)


def _alive(lock, now):
    return lock is not None and now - lock['beat'] < lock['ttl'] * 60


def blocker(resource, agent, now=None):
    """The other agent holding the resource, or None."""
    now = time.time() if now is None else now
    lock = _read(_file(resource))
    return lock['agent'] if _alive(lock, now) and lock['agent'] != agent else None


def claim(resource, agent, ttl=DEFAULT_TTL, now=None):
    now = time.time() if now is None else now
    path = _file(resource)
    lock = {'resource': resource, 'agent': agent, 'beat': now, 'since': now, 'ttl': ttl,
            'rev': _git('rev-parse', '--short', 'HEAD')}
    try:
        _write(path, lock, 'x')  # atomic: two agents cannot both create it
        return True
    except FileExistsError:
        old = _read(path)
    if _alive(old, now) and old['agent'] != agent:
        return False
    if old and old['agent'] != agent and resource.startswith('task:'):
        note(resource[5:], agent, 'repris à %s (sans signe de vie)' % old['agent'], now)
    if old and old['agent'] == agent:
        lock['since'] = old['since']
        lock['rev'] = old.get('rev', lock['rev'])
    _write(path, lock)
    return True


def release(resource, agent):
    path = _file(resource)
    lock = _read(path)
    if not lock or lock['agent'] != agent:
        return False
    os.remove(path)
    return True


def claims():
    return [c for c in (_read(os.path.join(folder(), n)) for n in sorted(os.listdir(folder())) if n.endswith('.lock')) if c]


def heartbeat(agent, now=None):
    now = time.time() if now is None else now
    for lock in claims():
        if lock['agent'] == agent:
            lock['beat'] = now
            _write(_file(lock['resource']), lock)


def note(task, agent, text, now=None):
    stamp = time.strftime('%Y-%m-%d %H:%M', time.localtime(time.time() if now is None else now))
    with open(_file(task, '.md'), 'a', encoding='utf-8') as f:
        f.write('- %s %s : %s\n' % (stamp, agent, text))


def notes(task):
    try:
        with open(_file(task, '.md'), encoding='utf-8') as f:
            return f.read()
    except OSError:
        return ''


def _git(*args):
    root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
    return subprocess.run(['git', '-C', root] + list(args), capture_output=True, text=True, encoding='utf-8').stdout.strip()


def handoff(task):
    lines = ['# Reprise de %s' % task, '', '## Notes', notes(task) or '(aucune)', '## Réservations']
    lines += ['- %s : %s (%s)' % (c['resource'], c['agent'], 'active' if _alive(c, time.time()) else 'abandonnée')
              for c in claims()] or ['(aucune)']
    lines += ['', '## Branches de la tâche', _git('branch', '--all', '--list', '*%s*' % task) or '(aucune)',
              '', '## Copies de travail', _git('worktree', 'list'),
              '', '## Travail non enregistré dans cette copie', _git('status', '--short') or '(rien)']
    return '\n'.join(lines)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('command', choices=['claim', 'beat', 'note', 'release', 'status', 'handoff', 'guard'])
    parser.add_argument('values', nargs='*')
    parser.add_argument('--agent', default=os.environ.get('AGENT_NAME', ''))
    parser.add_argument('--ttl', type=int, default=DEFAULT_TTL)
    args = parser.parse_args()
    sys.stdout.reconfigure(encoding='utf-8')

    if args.command in ('claim', 'beat', 'note', 'release') and not args.agent:
        parser.error('--agent ou AGENT_NAME requis')
    target = args.values[0] if args.values else ''
    if args.command == 'status':
        now = time.time()
        for c in claims():
            print('%-28s %-16s %s, vu il y a %d min, pris à %s' % (
                c['resource'], c['agent'], 'actif' if _alive(c, now) else 'ABANDONNÉ', (now - c['beat']) / 60,
                c.get('rev', '?')))
        return 0
    if args.command == 'beat':
        heartbeat(args.agent)
        return 0
    if not target:
        parser.error('ressource ou tâche requise')
    if args.command == 'claim':
        if not claim(target, args.agent, args.ttl):
            print('%s est tenu par %s' % (target, blocker(target, args.agent)))
            return 1
    elif args.command == 'release':
        return 0 if release(target, args.agent) else 1
    elif args.command == 'note':
        note(target, args.agent, ' '.join(args.values[1:]))
        heartbeat(args.agent)
    elif args.command == 'handoff':
        print(handoff(target))
    elif args.command == 'guard':
        other = blocker(target, args.agent)
        if other:
            print('%s est réservé par %s (coord.py status)' % (target, other), file=sys.stderr)
            return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
