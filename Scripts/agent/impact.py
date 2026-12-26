"""What a change can break elsewhere (R130): the systems touched, those they feed, and the checks to run before and after.

python Scripts/agent/impact.py                  files changed and not committed
python Scripts/agent/impact.py <commit>         since that commit
python Scripts/agent/impact.py --orphans        source files that belong to no system (exit 1 if any)
Map: docs/impacts.json."""
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


def systems():
    return json.loads((ROOT / 'docs' / 'impacts.json').read_text(encoding='utf-8'))['systems']


def owners(path, known):
    """Systems a file belongs to: a mark matches at the start of its name, or of its path when the mark has a slash."""
    name = path.rsplit('/', 1)[-1]
    return [s for s, d in known.items() if any(path.startswith(m) if '/' in m else name.startswith(m) for m in d['files'])]


def reach(touched, known):
    """The systems next in line: fed directly by the ones touched."""
    return sorted({f for s in touched for f in known[s]['feeds']} - set(touched))


def main(argv):
    known = systems()
    git = lambda *a: subprocess.run(['git', *a], cwd=ROOT, capture_output=True, text=True, encoding='utf-8').stdout.splitlines()
    if '--orphans' in argv:
        files = [f for f in git('ls-files', '-co', '--exclude-standard', 'Source/UnrealMCPTest', 'Scripts/ProceduralPlanet/explorer') if '/Tests/' not in f]
        lost = [f for f in files if not owners(f, known)]
        print('\n'.join(lost) or 'chaque fichier a son système')
        return 1 if lost else 0
    files = git('diff', '--name-only', argv[0]) if argv else [line[3:] for line in git('status', '--porcelain', '-uall')]
    touched = sorted({s for f in files for s in owners(f, known)})
    fed = reach(touched, known)
    print('touchés  :', ', '.join(touched) or 'aucun')
    print('en aval  :', ', '.join(fed) or 'aucun')
    checks = {}
    for s in touched + fed:
        for c in known[s]['checks']:
            checks.setdefault(c, []).append(s)
    for c, why in checks.items():
        print('  %-24s %s' % (c, ', '.join(why)))
    return 0


if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    sys.exit(main(sys.argv[1:]))
