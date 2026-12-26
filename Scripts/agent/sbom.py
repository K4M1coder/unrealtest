"""Builds the project's bill of materials from its files: docs/specs/audit/sbom.json and DEPENDANCES.md.

python Scripts/agent/sbom.py [dossier de sortie]
"""
import json
import os
import re
import subprocess
import sys
import uuid
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ENGINE = Path(os.environ.get('UE_ROOT', 'C:/Program Files/Epic Games/UE_5.9'))
OUT = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / 'docs' / 'specs' / 'audit'
UNKNOWN = 'à vérifier'


def read(path):
    return Path(path).read_text(encoding='utf-8-sig', errors='replace')


def command(*args):
    try:
        out = subprocess.run(args, capture_output=True, text=True, cwd=ROOT, shell=os.name == 'nt', timeout=120).stdout
    except (OSError, subprocess.SubprocessError):
        return UNKNOWN
    found = re.search(r'\d+\.\d+(\.\d+)?', out)
    return found.group(0) if found else UNKNOWN


def component(kind, group, name, version, licence=UNKNOWN, scope='required', **props):
    ref = '%s:%s' % (group.lower().replace(' ', '-'), name)
    return {'type': kind, 'bom-ref': ref, 'group': group, 'name': name, 'version': str(version), 'scope': scope,
            'licenses': [{'license': {'name': licence}}],
            'properties': [{'name': k.replace('_', '.'), 'value': str(v)} for k, v in props.items()]}


def plugins():
    """Project plugins, then every plugin the project file enables, described by its own manifest."""
    engine = {p.stem: p for p in (ENGINE / 'Engine' / 'Plugins').rglob('*.uplugin')}
    local = {p.stem: p for p in (ROOT / 'Plugins').rglob('*.uplugin')}
    enabled = {p['Name']: p.get('Enabled', False) for p in json.loads(read(ROOT / 'UnrealMCPTest.uproject'))['Plugins']}
    sources = read(ROOT / 'Source/UnrealMCPTest/UnrealMCPTest.Build.cs')
    scripts = ''.join(read(p) for p in (ROOT / 'Scripts').rglob('*.py'))
    out = []
    for name in sorted(set(enabled) | set(local)):
        path = local.get(name) or engine.get(name)
        info = json.loads(re.sub(r',(\s*[}\]])', r'\1', read(path))) if path else {}
        modules = [m['Name'] for m in info.get('Modules', [])]
        used = 'module lié au jeu' if any('"%s"' % m in sources for m in modules) else (
            'cité par les scripts' if name in scripts else 'aucune référence directe (usage par les assets non vérifié)')
        out.append(component(
            'library', 'ue-plugin', name, info.get('VersionName', UNKNOWN),
            'Unreal Engine EULA' if name in engine else UNKNOWN,
            'required' if used == 'module lié au jeu' else 'optional',
            origin='projet' if name in local else 'moteur',
            enabled=enabled.get(name, 'par défaut'),
            experimental=bool(info.get('IsExperimentalVersion') or info.get('IsBetaVersion')),
            usage=used))
    return out


def modules():
    text = read(ROOT / 'Source/UnrealMCPTest/UnrealMCPTest.Build.cs')
    names = []
    for block in re.findall(r'(?:Public|Private)DependencyModuleNames\.AddRange\(new string\[\] \{(.*?)\}', text, re.S):
        names += re.findall(r'"(\w+)"', block)
    return [component('library', 'ue-module', n, 'moteur', 'Unreal Engine EULA') for n in names]


def content():
    """One component per top folder of Content: size on disk, tracked files, whether the project points at it."""
    tracked = subprocess.run(['git', 'ls-files', '-z', 'Content'], capture_output=True, cwd=ROOT).stdout.split(b'\0')
    builders = ''.join(read(p) for p in list((ROOT / 'Scripts').rglob('*.py')) + list((ROOT / 'Source').rglob('*.cpp'))
                       + list((ROOT / 'Config').glob('*.ini')))
    out = []
    for folder in sorted(p for p in (ROOT / 'Content').iterdir() if p.is_dir()):
        size = sum(f.stat().st_size for f in folder.rglob('*') if f.is_file())
        if not size:
            continue
        prefix = ('Content/%s/' % folder.name).encode()
        out.append(component(
            'data', 'content', folder.name, 'non versionnée par son auteur', UNKNOWN,
            size_Mo=round(size / 1048576, 1), tracked_files=sum(t.startswith(prefix) for t in tracked),
            usage='cité par le code ou les scripts' if '/Game/%s' % folder.name in builders else 'référence directe absente'))
    return out


def tools():
    version = json.loads(read(ENGINE / 'Engine/Build/Build.version'))
    engine = '%(MajorVersion)s.%(MinorVersion)s.%(PatchVersion)s' % version
    rows = [component('framework', 'epic', 'Unreal Engine', engine, 'Unreal Engine EULA', changelist=version['Changelist'])]
    for name, args, licence, role in (
            ('Python', ('python', '--version'), 'PSF', 'scripts et suivi'),
            ('Node.js', ('node', '--version'), 'MIT', 'acpx'),
            ('Git', ('git', '--version'), 'GPL-2.0', 'versions'),
            ('Git LFS', ('git', 'lfs', 'version'), 'MIT', 'binaires'),
            ('Codex CLI', ('codex', '--version'), 'Apache-2.0', 'agent de développement'),
            ('Claude Code', ('claude', '--version'), UNKNOWN, 'agent de développement')):
        rows.append(component('application', 'tool', name, command(*args), licence, 'optional', usage=role))
    rows.append(component('application', 'npm', 'acpx', '0.25.0', 'MIT', 'optional', usage='client ACP, lancé par npx'))
    for name, licence in (('pillow', 'MIT-CMU'), ('yt-dlp', 'Unlicense'), ('youtube-transcript-api', 'MIT')):
        try:
            from importlib.metadata import version as installed
            found = installed(name)
        except Exception:
            found = UNKNOWN
        rows.append(component('library', 'pypi', name, found, licence, 'optional', usage='outils hors jeu'))
    for name, url in json.loads(read(ROOT / '.mcp.json'))['mcpServers'].items():
        rows.append(component('application', 'mcp', name, UNKNOWN, 'Unreal Engine EULA', 'optional', url=url.get('url', '')))
    return rows


def main():
    groups = [('Moteur, outils et services', tools()), ('Modules liés au module de jeu', modules()),
              ('Plugins', plugins()), ('Contenus', content())]
    components = [c for _, rows in groups for c in rows]
    root = 'app:UnrealMCPTest'
    bom = {'bomFormat': 'CycloneDX', 'specVersion': '1.5', 'serialNumber': 'urn:uuid:%s' % uuid.uuid5(uuid.NAMESPACE_URL, root),
           'version': 1, 'metadata': {'component': {'type': 'application', 'bom-ref': root, 'name': 'UnrealMCPTest'}},
           'components': components,
           'dependencies': [{'ref': root, 'dependsOn': [c['bom-ref'] for c in components if c['scope'] == 'required']}]}
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / 'sbom.json').write_text(json.dumps(bom, ensure_ascii=False, indent=1), encoding='utf-8')
    lines = ['# Dépendances', '', 'Généré par `python Scripts/agent/sbom.py` : ne pas éditer. Une licence « à vérifier » '
             'n’est écrite dans aucun fichier du projet.', '']
    for title, rows in groups:
        lines += ['## %s (%d)' % (title, len(rows)), '', '| Nom | Version | Licence | Détails |', '| --- | --- | --- | --- |']
        for c in rows:
            detail = ', '.join('%s : %s' % (p['name'], p['value']) for p in c['properties'])
            lines.append('| %s | %s | %s | %s |' % (c['name'], c['version'], c['licenses'][0]['license']['name'], detail))
        lines.append('')
    (OUT / 'DEPENDANCES.md').write_text('\n'.join(lines), encoding='utf-8')
    print('%d composants' % len(components))


if __name__ == '__main__':
    main()
