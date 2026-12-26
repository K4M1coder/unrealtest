# Suivi du projet. Source unique : docs/tracking.json ; docs/TASKS.md et docs/CRITERIA.md sont générés.
# Ne jamais modifier les deux fichiers générés à la main.
"""
python Scripts/agent/tasks.py next                         prochaine tâche à prendre
python Scripts/agent/tasks.py list [--status todo|doing|done|blocked] [--milestone M1]
python Scripts/agent/tasks.py show T010
python Scripts/agent/tasks.py start T010 --agent Claude
python Scripts/agent/tasks.py done T010 --proof "PIE : ..." [--rev SHA]  SHA : révision essayée (défaut HEAD)
python Scripts/agent/tasks.py block T010 --why "..."
python Scripts/agent/tasks.py add --milestone M1 --title "..." [--criteria C3,C4] [--depends T001]
python Scripts/agent/tasks.py score C3 2 --proof "..."     note un critère (0 à 3)
python Scripts/agent/tasks.py render                       régénère les fichiers
python Scripts/agent/tasks.py check                        contrôle la cohérence
"""
import argparse
import datetime
import json
import re
import pathlib
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
DATA = ROOT / 'docs' / 'tracking.json'
MARKS = {'todo': '[ ]', 'doing': '[~]', 'done': '[x]', 'blocked': '[!]'}
GENERATED = '<!-- Fichier généré par Scripts/agent/tasks.py depuis docs/tracking.json : ne pas modifier. -->'


# What a proof is about: once one of these changes, what was verified is no longer what is there.
# Content is left out: the editor rewrites assets on its own.
CODE = ('Source', 'Config', 'Scripts', 'factory', 'UnrealMCPTest.uproject')


def git(root, *args):
    run = subprocess.run(['git', '-C', str(root), *args], capture_output=True, text=True, encoding='utf-8')
    return run.stdout.strip() if run.returncode == 0 else None


def resolve(rev, root=ROOT):
    """The full id of the commit, or None."""
    return git(root, 'rev-parse', '--verify', '--quiet', rev + '^{commit}')


def changed_since(rev, root=ROOT):
    """Code files that differ from rev: committed later, modified or new."""
    changed = git(root, 'diff', '--name-only', rev, '--', *CODE) or ''
    new = git(root, 'ls-files', '--others', '--exclude-standard', '--', *CODE) or ''
    return sorted(set(changed.splitlines() + new.splitlines()))


def load():
    return json.loads(DATA.read_text(encoding='utf-8'))


def save(db):
    DATA.write_text(json.dumps(db, ensure_ascii=False, indent=1) + '\n', encoding='utf-8', newline='\n')
    render(db)


def find(items, ident):
    for item in items:
        if item['id'] == ident.upper():
            return item
    sys.exit('identifiant inconnu : ' + ident)


def ready(db, task):
    return all(find(db['tasks'], d)['status'] == 'done' for d in task['depends'])


def line(task):
    text = '%s %s · %s' % (MARKS[task['status']], task['id'], task['title'])
    if task['criteria']:
        text += ' — ' + ', '.join(task['criteria'])
    if task['depends']:
        text += ' (après ' + ', '.join(task['depends']) + ')'
    if task['status'] == 'doing' and task['agent']:
        text += ' **[%s]**' % task['agent']
    if task['note']:
        text += ' — ' + task['note']
    return text


def tasks_md(db):
    tasks = db['tasks']
    done = sum(t['status'] == 'done' for t in tasks)
    out = [GENERATED, '', '# Tâches', '', 'Statuts : `[ ]` à faire · `[~]` en cours · `[x]` vérifié · `[!]` bloqué',
           '', '**%d / %d tâches vérifiées.**' % (done, len(tasks)), '',
           '| Jalon | Objectif | Fait |', '|---|---|---|']
    for key, name in db['milestones'].items():
        mine = [t for t in tasks if t['milestone'] == key]
        out.append('| %s | %s | %d / %d |' % (key, name, sum(t['status'] == 'done' for t in mine), len(mine)))
    for key, name in db['milestones'].items():
        out += ['', '## %s — %s' % (key, name), '']
        out += ['- ' + line(t) for t in tasks if t['milestone'] == key]
    return '\n'.join(out) + '\n'


def criteria_md(db):
    crit = db['criteria']
    got = sum(c['score'] >= 2 for c in crit)
    out = [GENERATED, '', '# Critères de succès', '',
           '**Note** : 0 absent · 1 écrit ou créé, non testé · 2 vérifié en jeu · 3 atteint la référence visée.',
           'Un critère est acquis à partir de 2, avec une preuve (capture, mesure, essai en jeu).', '',
           '**%d / %d critères acquis.**' % (got, len(crit))]
    for key, name in db['areas'].items():
        out += ['', '## %s. %s' % (key, name), '', '| ID | Critère vérifiable | Note | Preuve ou état |', '|---|---|---|---|']
        out += ['| %s | %s | %d | %s |' % (c['id'], c['text'], c['score'], c['proof'])
                for c in crit if c['id'].startswith(key)]
    out += ['', '## Historique', '', '| Date | Acquis | Total |', '|---|---|---|']
    out += ['| %s | %d | %d |' % (h['date'], h['got'], h['total']) for h in db['history']]
    return '\n'.join(out) + '\n'


def render(db):
    for name, text in (('TASKS.md', tasks_md(db)), ('CRITERIA.md', criteria_md(db))):
        (ROOT / 'docs' / name).write_text(text, encoding='utf-8', newline='\n')


def demand_problems(ledger, cahier, ids, crit):
    """Chaque demande de docs/DEMANDES.md est suivie, chaque exigence et chaque message y figurent."""
    requirements = set(re.findall(r'^\| (R\d+) \|', cahier, re.M))
    problems, cited, messages = [], set(), set()
    for row in re.findall(r'^\| D\d+ \|.*$', ledger, re.M):
        cells = [c.strip() for c in row.strip().strip('|').split('|')]
        if len(cells) != 6:
            problems.append(cells[0] + ' : six colonnes attendues')
            continue
        ident, message, kind, _, asked, follow = cells
        messages.update(int(n) for n in re.findall(r'\d+', message))
        asked = re.findall(r'\bR\d+\b', asked)
        refs = re.findall(r'\b(?:[A-G]\d+|T\d{3})\b', follow)
        cited.update(asked)
        problems += [ident + ' : référence inconnue ' + r for r in asked if r not in requirements]
        problems += [ident + ' : référence inconnue ' + r for r in sorted(refs) if r not in ids | crit]
        if kind in ('ajout', 'correction') and not (asked and refs):
            problems.append(ident + ' : ' + kind + ' sans exigence ou sans tâche ni critère')
    problems += [r + ' : aucune demande ne la cite' for r in sorted(requirements - cited, key=lambda r: int(r[1:]))]
    holes = set(range(max(messages, default=-1) + 1)) - messages
    return problems + ['message %d : absent du registre' % n for n in sorted(holes)]


def unlinked(subjects):
    """Commits that change behaviour or code without naming their task."""
    return [s for s in subjects if re.match(r'(feat|fix|test|perf|refactor)\b', s) and not re.search(r'\bT\d{3}\b', s)]


# The rule (R108) holds for what comes after this commit; the older ones are signed and stay as they are.
DOCUMENTED_SINCE = '6f1e388'


def undocumented(commits):
    """Commits, as (subject, files), that change the project without its documentation."""
    under = lambda file, roots: any(file == r or file.startswith(r + '/') for r in roots)
    return [subject for subject, files in commits if any(under(f, CODE + ('Content',)) for f in files)
            and not any(under(f, ('docs', 'CHANGELOG.md')) for f in files)]


def same_code(rev, proof):
    """True when no code differs between the reviewed revision and the proven one."""
    done = subprocess.run(['git', '-C', str(ROOT), 'diff', '--quiet', rev, proof, '--', *CODE], capture_output=True)
    return done.returncode == 0


def review_missing(task, rev, unchanged=same_code):
    """Why a task that asks for an independent review cannot be closed on `rev`, or None."""
    if not task.get('review_required'):
        return None
    others = [r for r in task.get('reviews', []) if r['agent'].lower() != task['agent'].lower()]
    if not others:
        return 'relecture par un autre agent exigée'
    last = others[-1]
    if not unchanged(last['rev'], rev):
        return 'la relecture porte sur une autre révision'
    return 'le relecteur refuse' if last['verdict'] != 'accepte' else None


def check(db):
    problems = []
    ids = {t['id'] for t in db['tasks']}
    crit = {c['id'] for c in db['criteria']}
    for t in db['tasks']:
        problems += ['%s : dépendance inconnue %s' % (t['id'], d) for d in t['depends'] if d not in ids]
        problems += ['%s : critère inconnu %s' % (t['id'], c) for c in t['criteria'] if c not in crit]
        if t.get('rev') and not resolve(t['rev']):
            problems.append(t['id'] + ' : révision de la preuve introuvable')
        if t['status'] == 'done' and t.get('review_required') and not t.get('reviews'):
            problems.append(t['id'] + ' : terminée sans la relecture exigée')
        if t['status'] == 'done' and not t['proof']:
            problems.append(t['id'] + ' : terminée sans preuve')
        if t['status'] == 'doing' and not t['agent']:
            problems.append(t['id'] + ' : en cours sans agent')
    covered = {c for t in db['tasks'] for c in t['criteria']}
    problems += [c + " : aucun travail ne le couvre" for c in sorted(crit - covered)]
    problems += [c['id'] + ' : acquis sans preuve' for c in db['criteria'] if c['score'] >= 2 and not c['proof']]
    for name, text in (('TASKS.md', tasks_md(db)), ('CRITERIA.md', criteria_md(db))):
        path = ROOT / 'docs' / name
        if not path.exists() or path.read_text(encoding='utf-8') != text:
            problems.append(name + ' : différent des données, lancer « render »')
    ledger = ROOT / 'docs/DEMANDES.md'
    if ledger.exists():
        cahier = (ROOT / 'docs/CAHIER_DES_CHARGES.md').read_text(encoding='utf-8')
        problems += demand_problems(ledger.read_text(encoding='utf-8'), cahier, ids, crit)
    version = (ROOT / 'VERSION').read_text(encoding='utf-8').strip()
    if 'ProjectVersion=%s\n' % version not in (ROOT / 'Config/DefaultGame.ini').read_text(encoding='utf-8'):
        problems.append('DefaultGame.ini : ProjectVersion différent de VERSION')
    if '## [%s]' % version not in (ROOT / 'CHANGELOG.md').read_text(encoding='utf-8'):
        problems.append('CHANGELOG.md : pas de section pour la version ' + version)
    print('\n'.join(problems) if problems else 'suivi cohérent')
    return 1 if problems else 0


def main():
    sys.stdout.reconfigure(encoding='utf-8')
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('command', choices=['next', 'list', 'show', 'start', 'done', 'block', 'add', 'score', 'render', 'check', 'commits', 'require-review', 'review'])
    parser.add_argument('ident', nargs='?')
    parser.add_argument('value', nargs='?', type=int, choices=range(4))
    for option in ('verdict', 'rev', 'status', 'milestone', 'agent', 'proof', 'why', 'title', 'criteria', 'depends'):
        parser.add_argument('--' + option)
    args = parser.parse_args()
    db = load()

    if args.command == 'next':
        doing = [t for t in db['tasks'] if t['status'] == 'doing']
        order = list(db['milestones'])
        todo = sorted((t for t in db['tasks'] if t['status'] == 'todo' and ready(db, t)),
                      key=lambda t: order.index(t['milestone']))
        print('\n'.join(line(t) for t in doing + todo[:3]))
    elif args.command == 'list':
        for t in db['tasks']:
            if args.status in (None, t['status']) and args.milestone in (None, t['milestone']):
                print(line(t))
    elif args.command == 'commits':
        # What the branch is about to bring to the integration branch.
        subjects = git(ROOT, 'log', '--format=%s', args.ident or 'master..HEAD')
        if subjects is None:
            print('plage de commits introuvable')
            return 1
        bare = unlinked(subjects.splitlines())
        print('\n'.join('commit sans tâche : ' + s for s in bare) if bare else 'commits liés à leur tâche')
        # The documentation follows in the same commit.
        since = ['^' + DOCUMENTED_SINCE] if resolve(DOCUMENTED_SINCE) else []
        log = git(ROOT, 'log', '--no-merges', '--no-renames', '--name-only', '--format=%x00%s', args.ident or 'master..HEAD', *since)
        entries = [e.strip().splitlines() for e in (log or '').split('\0') if e.strip()]
        late = undocumented([(e[0], [f for f in e[1:] if f]) for e in entries])
        print('\n'.join('commit sans documentation : ' + s for s in late) if late else 'documentation dans les mêmes commits')
        return 1 if bare or late else 0
    elif args.command == 'show':
        task = find(db['tasks'], args.ident)
        print(json.dumps(task, ensure_ascii=False, indent=1))
        for c in task['criteria']:
            item = find(db['criteria'], c)
            print(c, '(note %d)' % item['score'], item['text'])
    elif args.command in ('start', 'done', 'block'):
        task = find(db['tasks'], args.ident)
        if args.command == 'start':
            if not args.agent:
                sys.exit('--agent obligatoire')
            task.update(status='doing', agent=args.agent)
        elif args.command == 'done':
            if not args.proof:
                sys.exit('--proof obligatoire : dire ce qui a été vérifié')
            rev = resolve(args.rev or 'HEAD')
            if not rev:
                sys.exit('--rev : commit inconnu')
            changed = changed_since(rev)
            if changed:
                sys.exit('preuve refusée, code différent de la révision essayée (enregistrer puis réessayer) :\n  '
                         + '\n  '.join(changed))
            if review_missing(task, rev):
                sys.exit(review_missing(task, rev))
            task.update(status='done', proof=args.proof, note='', rev=rev)
        else:
            if not args.why:
                sys.exit('--why obligatoire')
            task.update(status='blocked', note=args.why)
        task['updated'] = datetime.date.today().isoformat()
        save(db)
        print(line(task))
    elif args.command in ('require-review', 'review'):
        task = find(db['tasks'], args.ident)
        if args.command == 'require-review':
            task['review_required'] = True
        else:
            if not (args.agent and args.proof and args.verdict in ('accepte', 'refuse')):
                sys.exit('--agent, --proof et --verdict accepte|refuse obligatoires')
            task.setdefault('reviews', []).append({'agent': args.agent, 'verdict': args.verdict,
                                                   'proof': args.proof, 'rev': resolve(args.rev or 'HEAD')})
        task['updated'] = datetime.date.today().isoformat()
        save(db)
        print(line(task))
    elif args.command == 'add':
        if not args.title or args.milestone not in db['milestones']:
            sys.exit('--title et --milestone (%s) obligatoires' % ', '.join(db['milestones']))
        number = 1 + max((int(t['id'][1:]) for t in db['tasks']), default=0)
        task = dict(id='T%03d' % number, milestone=args.milestone, title=args.title, status='todo', agent='',
                    criteria=args.criteria.split(',') if args.criteria else [],
                    depends=args.depends.split(',') if args.depends else [], proof='', note='',
                    updated=datetime.date.today().isoformat())
        db['tasks'].append(task)
        save(db)
        print(line(task))
    elif args.command == 'score':
        item = find(db['criteria'], args.ident)
        if args.value is None or (args.value >= 2 and not args.proof):
            sys.exit('note de 0 à 3 ; --proof obligatoire à partir de 2')
        item['score'] = args.value
        item['proof'] = args.proof or item['proof']
        today = datetime.date.today().isoformat()
        entry = dict(date=today, got=sum(c['score'] >= 2 for c in db['criteria']), total=len(db['criteria']))
        if db['history'] and db['history'][-1]['date'] == today:
            db['history'][-1] = entry
        else:
            db['history'].append(entry)
        save(db)
        print(item['id'], item['score'], item['proof'])
    elif args.command == 'render':
        render(db)
    else:
        sys.exit(check(db))


if __name__ == '__main__':
    sys.exit(main())
