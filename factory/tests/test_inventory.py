"""python -m unittest discover -s tests   (from the factory folder)"""
import json
import pathlib
from unittest import mock
import os
import shutil
import subprocess
import sys
import tempfile
import time
import unittest

HERE = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(HERE))
from specfactory import inventory  # noqa: E402


def project(files):
    root = pathlib.Path(tempfile.mkdtemp())
    for name, text in files.items():
        path = root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding='utf-8')
    return root


SAMPLE = {
    'src/app.py': 'print(1)\n',
    'tests/test_app.py': 'pass\n',
    'README.md': '# x\n',
    'package.json': '{"scripts": {"test": "node t.js", "build": "node b.js"}}',
    'node_modules/dep/index.js': 'x',
}


def snapshot(root):
    return {p.relative_to(root).as_posix(): p.read_bytes() for p in root.rglob('*') if p.is_file()}


class Inventory(unittest.TestCase):
    def test_sorts_files_by_what_they_are(self):
        found = inventory.take(project(SAMPLE))
        kinds = {f['path']: (f['kind'], f['language']) for f in found['files']}
        self.assertEqual(kinds['src/app.py'], ('source', 'Python'))
        self.assertEqual(kinds['tests/test_app.py'], ('test', 'Python'))
        self.assertEqual(kinds['README.md'], ('doc', 'Markdown'))
        self.assertEqual(kinds['package.json'][0], 'build')
        self.assertNotIn('node_modules/dep/index.js', kinds)

    def test_finds_how_to_build_and_test(self):
        commands = inventory.take(project(SAMPLE))['commands']
        self.assertIn({'kind': 'test', 'command': 'npm run test', 'source': 'package.json'}, commands)
        self.assertIn({'kind': 'build', 'command': 'npm run build', 'source': 'package.json'}, commands)

    def test_two_runs_agree_and_nothing_is_written(self):
        root = project(SAMPLE)
        before = snapshot(root)
        self.assertEqual(json.dumps(inventory.take(root)), json.dumps(inventory.take(root)))
        self.assertEqual(snapshot(root), before)

    def test_says_whether_spec_kit_is_there(self):
        self.assertFalse(inventory.take(project(SAMPLE))['speckit'])
        self.assertTrue(inventory.take(project({'.specify/memory/constitution.md': 'x'}))['speckit'])

    def test_in_a_git_project_ignored_files_are_left_out(self):
        root = project({'a.py': '1', 'secret.env': 'k', '.gitignore': 'secret.env\n'})
        subprocess.run(['git', '-C', str(root), 'init', '-q'], check=True)
        paths = [f['path'] for f in inventory.take(root)['files']]
        self.assertIn('a.py', paths)
        self.assertNotIn('secret.env', paths)

    def test_a_hostile_repository_runs_nothing(self):
        root = project({'a.py': '1'})
        subprocess.run(['git', '-C', str(root), 'init', '-q'], check=True)
        marker = root.parent / (root.name + '.ran')
        for key in ('core.fsmonitor', 'core.untrackedCache'):
            value = 'echo x > "%s"; false' % marker.as_posix() if key == 'core.fsmonitor' else 'true'
            subprocess.run(['git', '-C', str(root), 'config', key, value], check=True)
        inventory.take(root)
        self.assertFalse(marker.exists(), 'the project made the inventory run its command')

    def test_nothing_outside_the_project_is_read(self):
        outside = project({'private.txt': 'x'})
        root = project({'a.py': '1'})
        if subprocess.run(['cmd', '/c', 'mklink', '/J', str(root / 'link'), str(outside)] if sys.platform == 'win32'
                          else ['ln', '-s', str(outside), str(root / 'link')], capture_output=True).returncode:
            self.skipTest('no links here')
        self.assertEqual([f['path'] for f in inventory.take(root)['files']], ['a.py'])

    def test_secret_looking_files_are_listed_but_never_read(self):
        found = inventory.take(project({'.env': 'TOKEN=abc', 'keys/id_rsa': 'xx'}))
        for f in found['files']:
            self.assertEqual((f['kind'], f['sha256']), ('secret', None), f['path'])

    def test_a_password_written_in_a_file_makes_it_a_secret(self):
        word = 'PASS' + 'WORD'
        held = {'src/settings.py': 'DB_%s = "hunter22"\n' % word, 'a.js': 'const x = {api_' + 'key: "a1b2c3d4"};\n',
                'b.json': '{"client_' + 'secret": "a1b2c3d4"}\n', 'c.yml': '  %s: hunter22\n' % word.lower()}
        free = {'d.py': '%s = os.environ["DB_%s"]\n' % (word, word), 'e.py': '%s = ""\n' % word,
                'f.yml': '%s: ${DB_%s}\n' % (word.lower(), word), 'g.py': 'def check(%s):\n    pass\n' % word.lower()}
        kinds = {f['path']: f['kind'] for f in inventory.take(project(dict(held, **free)))['files']}
        self.assertEqual({n for n in kinds if kinds[n] == 'secret'}, set(held))

    def test_long_values_long_names_and_database_addresses_are_secrets(self):
        word = 'PASS' + 'WORD'
        held = {'a.py': 'TOKEN_%s = "%s"\n' % (word, 'x' * 1000), 'b.py': 'secret_%s = "hunter22"\n' % ('k' * 60),
                'c.py': 'DATABASE_URL = "postgres:' + '//user:motdepasse@h/db"\n'}
        free = {'d.py': 'URL = "https://example.org:443/a@b"\n', 'e.py': 'U = "postgres://user:${PW}@h/db"\n'}
        kinds = {f['path']: f['kind'] for f in inventory.take(project(dict(held, **free)))['files']}
        self.assertEqual({n for n in kinds if kinds[n] == 'secret'}, set(held))

    def test_a_file_built_to_stall_the_search_is_read_quickly(self):
        traps = {'a.py': 'pass' 'wd' * 40000, 'b.yml': '-' * 200000 + '\n', 'c.yml': ('sec' 'ret') * 30000}
        root = project(traps)
        start = time.monotonic()
        inventory.take(root)
        self.assertLess(time.monotonic() - start, 5)

    def test_tools_are_never_taken_from_the_current_folder(self):
        hostile = project({'git.exe': '', 'git': '', 'git.bat': ''})
        for name in ('git', 'git.exe'):
            os.chmod(hostile / name, 0o755)
        here = os.getcwd()
        os.chdir(hostile)
        self.addCleanup(os.chdir, here)
        with mock.patch.dict(os.environ, PATH=os.pathsep.join(['.', '', str(hostile), os.environ['PATH']])):
            found = pathlib.Path(inventory.executable('git'))
        self.assertNotEqual(found.parent.resolve(), hostile.resolve())
        self.assertTrue(found.is_absolute())

    def test_bearer_tokens_and_authentication_files_are_secrets(self):
        word = 'Bear' 'er'
        held = {'a.py': 'H = {"Authorization": "%s abcdef0123456789"}\n' % word, 'auth.json': '{}',
                'conf/b.json': '{"authorization":"%s secret-inconnu"}\n' % word}
        free = {'c.py': 'H = "%s " + token\n' % word, 'd.md': 'The %s of this.\n' % word.lower()}
        kinds = {f['path']: f['kind'] for f in inventory.take(project(dict(held, **free)))['files']}
        self.assertEqual({n for n in kinds if kinds[n] == 'secret'}, set(held))

    def test_works_once_copied_away(self):
        away = pathlib.Path(tempfile.mkdtemp()) / 'factory'
        shutil.copytree(HERE, away, ignore=shutil.ignore_patterns('__pycache__'))
        out = away.parent / 'inventory.json'
        subprocess.run([sys.executable, '-m', 'specfactory', 'inventory', str(project(SAMPLE)), '--out', str(out)],
                       cwd=away, check=True, capture_output=True)
        self.assertEqual(json.loads(out.read_text(encoding='utf-8'))['summary']['Python'], 2)

    def test_refuses_to_write_inside_the_project(self):
        root = project(SAMPLE)
        run = subprocess.run([sys.executable, '-m', 'specfactory', 'inventory', str(root), '--out', str(root / 'i.json')],
                             cwd=HERE, capture_output=True)
        self.assertNotEqual(run.returncode, 0)
        self.assertFalse((root / 'i.json').exists())


if __name__ == '__main__':
    unittest.main()

class UntrustedGit(unittest.TestCase):
    def test_a_missing_object_never_makes_git_run_the_command_a_repository_names(self):
        import subprocess, tempfile, pathlib
        root = pathlib.Path(tempfile.mkdtemp())
        marker = root.parent / (root.name + '.ran')

        def plain(*args):
            return subprocess.run(['git', '-C', str(root), *args], capture_output=True, text=True)

        plain('init', '-q', '-b', 'main')
        (root / 'a.txt').write_text('hello\n', encoding='utf-8')
        plain('add', '-A')
        plain('-c', 'user.name=t', '-c', 'user.email=t@localhost', '-c', 'commit.gpgsign=false', 'commit', '-qm', 'x')
        blob = plain('rev-parse', 'HEAD:a.txt').stdout.strip()
        loose = root / '.git' / 'objects' / blob[:2] / blob[2:]
        loose.chmod(0o666)
        loose.unlink()
        # A partial clone: the missing object is fetched from the promisor remote, here a command.
        command = 'ext::touch %s' % marker.as_posix()
        for key, value in (('core.repositoryformatversion', '1'), ('extensions.partialClone', 'origin'),
                           ('remote.origin.url', command), ('remote.origin.promisor', 'true'),
                           ('protocol.ext.allow', 'always')):
            plain('config', key, value)
        plain('cat-file', '-p', blob)
        self.assertTrue(marker.exists(), 'the trap itself does not work, the test would prove nothing')
        marker.unlink()
        inventory.git(root, 'cat-file', '-p', blob)
        self.assertFalse(marker.exists())



class EnvironmentAllowList(unittest.TestCase):
    def test_only_allowed_variables_reach_agents(self):
        fake = {'PATH': '/bin', 'HOME': '/h', 'SystemRoot': 'C:\\Windows', 'OP_SERVICE_ACCOUNT_TOKEN': 'x',
                'GITHUB_TOKEN': 'y', 'AWS_SECRET_ACCESS_KEY': 'z', 'ANTHROPIC_API_KEY': 'k', 'MY_PASSWORD': 'p'}
        with mock.patch.dict(os.environ, fake, clear=True):
            env = inventory.environment()
        for name in ('GITHUB_TOKEN', 'AWS_SECRET_ACCESS_KEY', 'ANTHROPIC_API_KEY', 'MY_PASSWORD',
                     'OP_SERVICE_ACCOUNT_TOKEN'):
            self.assertNotIn(name, env)
        self.assertEqual(env['PATH'], '/bin')
        self.assertEqual(env['HOME'], '/h')
        self.assertEqual({k.upper(): v for k, v in env.items()}['SYSTEMROOT'], 'C:\\Windows')
        self.assertEqual(env['OP_BIOMETRIC_UNLOCK_ENABLED'], 'false')
