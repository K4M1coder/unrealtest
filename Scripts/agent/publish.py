"""The public edition (R162): the history of the project, filtered, on top of what github.com/K4M1coder/unrealtest already shows.
python Scripts/agent/publish.py <workshop folder>   builds it in a bare repository of its own and checks it; never sends anything.
Sending is a separate step, on the owner's word only: docs/procedures/publication.md."""
import argparse
import fnmatch
import os
import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
WHO = ('K4M1coder', '11665541+K4M1coder@users.noreply.github.com')
NOTE = ROOT / 'docs/procedures/edition-publique.md'
MAP = ROOT / '.git/unrealtest-commit-map.tsv'
EXPLORER = 'Content/ProceduralPlanet/Explorer/'
# Of Content, only what the project's own scripts made: everything else belongs to someone (K10).
FOLLOWED = [EXPLORER + n + '.uasset' for n in (
    'BP_PlanetGameMode MI_Glass MI_PaintDark MI_PaintOrange MI_PaintWhite MPC_PlanetWind M_Mote M_Paint M_PlanetMark M_PlanetOcean '
    'M_PlanetTerrain M_PlanetUnderwater M_PlanetWet SM_Boat SM_Plane').split()] + ['Content/ProceduralPlanet/PlanetExplorer.umap']
# These join in the last commit only, as they are today: their past versions were not looked at.
TODAY = [EXPLORER + n for n in ('Fauna/*', 'Sea/*', 'SM_*', 'M_*', 'MI_*', 'MPC_*', 'RT_*', 'PCG_Site*')]
# Copies of an engine material, instances of bought ones.
NEVER_TODAY = [EXPLORER + n for n in ('M_PlanetClouds.*', 'MI_PlanetClouds.*', 'MI_Basalt*', 'MI_*Chaos.*')]
NEVER = ['.claude/*', '.gitattributes', 'Skills/veille-video/*', 'docs/procedures/secrets-1password.md', 'Plugins/Marketplace/*', 'docs/Echelle_cosmique*']
# The names of this machine are read from it, not written here.
PRIVATE = [pathlib.Path.home().name.encode(), subprocess.run(['git', 'config', 'user.email'], cwd=ROOT, capture_output=True).stdout.split(b'@')[0]]
WORDS = [(re.escape(PRIVATE[0]), b'compte-local'), (b'compte-local', b'compte-local')]
SECRETS = re.compile(rb'ops_ey[\w-]{20}|gh[pousr]_\w{30}|github_pat_\w{20}|sk-[\w-]{30}|AKIA[0-9A-Z]{16}|AIza[\w-]{35}|xox[abp]-\w{10}|-----BEGIN [A-Z ]*PRIVATE KEY'
                     rb'|eyJ[\w-]{20,}\.eyJ')
MAIL = re.compile(rb'[\w.+-]+@[\w-]+\.(?:com|net|org|fr|io|dev)\b')
LFS = b'version https://git-lfs.github.com/spec/v1'


def git(*words, repo=ROOT, data=None, **env):
    done = subprocess.run(['git', *words], cwd=repo, input=data, capture_output=True, env={**os.environ, 'GIT_NO_REPLACE_OBJECTS': '1', **env})
    if done.returncode:
        sys.exit('git %s: %s' % (' '.join(words)[:200], done.stderr.decode('utf-8', 'replace')))
    return done.stdout


def any_of(path, patterns):
    return any(fnmatch.fnmatchcase(path, p) for p in patterns)


def shown(path, last):
    if any_of(path, NEVER):
        return False
    if not path.startswith('Content/'):
        return True
    return path in FOLLOWED or (last and any_of(path, TODAY) and not any_of(path, NEVER_TODAY))


class Workshop:
    def __init__(self, folder):
        self.repo = pathlib.Path(folder)
        if self.repo.exists():
            sys.exit('%s exists' % self.repo)
        git('init', '-q', '--bare', str(self.repo))
        objects = (ROOT / '.git/objects').resolve().as_posix()
        (self.repo / 'objects/info/alternates').write_text(objects + '\n', newline='\n')
        self.known, self.found = {}, []
        self.cat = subprocess.Popen(['git', 'cat-file', '--batch'], cwd=ROOT, stdin=subprocess.PIPE, stdout=subprocess.PIPE)

    def read(self, sha):
        self.cat.stdin.write(sha.encode() + b'\n')
        self.cat.stdin.flush()
        size = int(self.cat.stdout.readline().split()[2])
        data = self.cat.stdout.read(size)
        self.cat.stdout.read(1)
        return data

    def blob(self, sha, path):
        """What the public sees of this file: the file itself instead of its LFS card, and no private word."""
        if sha not in self.known:
            old = data = self.read(sha)
            if data.startswith(LFS):
                oid = re.search(rb'sha256:(\w+)', data)[1].decode()
                data = (ROOT / '.git/lfs/objects' / oid[:2] / oid[2:4] / oid).read_bytes()
            if b'\0' not in data[:8000]:
                for word, other in WORDS:
                    data = re.sub(word, other, data)
            wide = data.replace(b'\0', b'')
            for what in set(SECRETS.findall(data)) | {w for w in PRIVATE if w and w in wide}:
                self.found.append((path, what[:12]))
            for mail in set(MAIL.findall(data)) if b'\0' not in data[:8000] else ():
                self.found.append((path, mail))
            if len(data) > 95e6:
                self.found.append((path, b'%d MB' % (len(data) / 1e6)))
            self.known[sha] = sha if data == old else git('hash-object', '-w', '--stdin', repo=self.repo, data=data).decode().strip()
        return self.known[sha]

    def tree(self, commit, last=False):
        lines = []
        for entry in git('ls-tree', '-r', '-z', commit).split(b'\0')[:-1]:
            head, path = entry.split(b'\t', 1)
            mode, kind, sha = head.decode().split()
            name = path.decode()
            if kind == 'blob' and shown(name, last):
                new = self.blob(sha, name)
                if name == 'README.md' and last:
                    page = git('show', '%s:README.md' % commit).replace(b'\r\n', b'\n')
                    assert page.count(b'\n## Lancer\n') == 1, 'README.md: where to put the note?'
                    page = page.replace(b'\n## Lancer\n', b'\n' + NOTE.read_bytes().replace(b'\r\n', b'\n').rstrip() + b'\n\n## Lancer\n')
                    new = git('hash-object', '-w', '--stdin', repo=self.repo, data=page).decode().strip()
                lines.append(b'%s %s\t%s' % (mode.encode(), new.encode(), path))
        index = str(self.repo / 'publish.index')
        pathlib.Path(index).unlink(missing_ok=True)
        git('update-index', '-z', '--index-info', repo=self.repo, data=b'\0'.join(lines) + b'\0', GIT_INDEX_FILE=index)
        return git('write-tree', repo=self.repo, GIT_INDEX_FILE=index).decode().strip()

    def commit(self, tree, parents, message, when, then):
        env = {'GIT_AUTHOR_NAME': WHO[0], 'GIT_AUTHOR_EMAIL': WHO[1], 'GIT_COMMITTER_NAME': WHO[0], 'GIT_COMMITTER_EMAIL': WHO[1],
               'GIT_AUTHOR_DATE': when, 'GIT_COMMITTER_DATE': then}
        return git('-c', 'commit.gpgsign=false', 'commit-tree', tree, *[w for p in parents for w in ('-p', p)], repo=self.repo, data=message, **env).decode().strip()


def main():
    ask = argparse.ArgumentParser()
    ask.add_argument('folder')
    ask.add_argument('--message', default='Publier l’état courant de la planète procédurale')
    args = ask.parse_args()
    pairs = [line.split('\t') for line in MAP.read_text(encoding='utf-8').split('\n') if line.strip()]
    public = {a: b for a, b in pairs}
    tip = git('rev-parse', 'refs/remotes/public/main').decode().strip()
    since = pairs[-1][0]
    head = git('rev-parse', 'HEAD').decode().strip()
    shop = Workshop(args.folder)
    todo = git('rev-list', '--reverse', '--topo-order', '%s..%s' % (since, head)).decode().split()
    for n, one in enumerate(todo):
        parents, when, then = git('show', '-s', '--format=%P%n%ad%n%cd', '--date=raw', one).decode().split('\n')[:3]
        message = git('show', '-s', '--format=%B', one).rstrip() + b'\n'
        for word, other in WORDS:
            message = re.sub(word, other, message)
        if SECRETS.search(message) or MAIL.search(message):
            shop.found.append(('message of ' + one[:9], b'secret or address'))
        # The first new commit follows what is already online, its publication note included: nothing is rewritten there.
        kept = [tip if p == since else public[p] for p in parents.split()]
        public[one] = shop.commit(shop.tree(one), kept, message, when, then)
        if n % 50 == 0:
            print(n, '/', len(todo), flush=True)
    now = git('show', '-s', '--format=%cd', '--date=raw', head).decode().strip()
    top = shop.commit(shop.tree(head, True), [public[head]], args.message.encode() + b'\n', now, now)
    git('update-ref', 'refs/heads/main', top, repo=shop.repo)
    (shop.repo / 'commit-map.tsv').write_text(''.join('%s\t%s\n' % (o, public[o]) for o in todo), newline='\n')
    print('%d commits on %s, top %s' % (len(todo) + 1, tip[:9], top))
    for path, what in shop.found:
        print('LOOK AT', path, what.decode('utf-8', 'replace'))
    return 1 if shop.found else 0


if __name__ == '__main__':
    sys.exit(main())
