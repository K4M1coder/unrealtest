"""python -m unittest discover -s tests   (from the factory folder)"""
import pathlib
import subprocess
import sys
import tempfile
import unittest

HERE = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(HERE))
from specfactory import rules  # noqa: E402


def git(root, *args):
    return subprocess.run(['git', '-C', str(root), *args], check=True, capture_output=True, text=True).stdout.strip()


def write(root, files):
    for name, text in files.items():
        (root / name).parent.mkdir(parents=True, exist_ok=True)
        (root / name).write_text(text, encoding='utf-8')


def repository(files):
    root = pathlib.Path(tempfile.mkdtemp())
    git(root, 'init', '-q', '-b', 'main')
    for key, value in (('user.name', 't'), ('user.email', 't@localhost'), ('commit.gpgsign', 'false')):
        git(root, 'config', key, value)
    write(root, files)
    git(root, 'add', '-A')
    git(root, 'commit', '-qm', 'chore: start', '--allow-empty')
    return root


def commit(root, message, files):
    write(root, files)
    git(root, 'add', '-A')
    git(root, 'commit', '-qm', message)


SOUND = {'specs/001-sum/spec.md': '# Sum\n\n## Critères d’acceptation\n- 1 + 1 = 2\n',
         'specs/001-sum/tasks.md': '- [ ] T001 Add the sum in src/sum.py\n'}


class Rules(unittest.TestCase):
    def test_the_rules_are_written_once_and_say_what_is_not_checked(self):
        root = pathlib.Path(tempfile.mkdtemp())
        path = rules.start(root)
        text = path.read_text(encoding='utf-8')
        for word in ('DDD', 'SDD', 'TDD', 'SOLID', 'KISS', 'DRY', 'SMART', 'PDCA', 'relecture'):
            self.assertIn(word, text)
        with self.assertRaises(rules.Refused):
            rules.start(root)

    def test_reading_the_history_runs_no_program_named_by_the_project(self):
        root = repository(SOUND)
        since = git(root, 'rev-parse', 'HEAD')
        marker = root.parent / (root.name + '.ran')
        helper = root / '.git' / 'helper.sh'
        helper.write_text('#!/bin/sh\necho ran > "%s"\n' % marker.as_posix(), encoding='utf-8', newline='\n')
        helper.chmod(0o755)
        # A commit that carries a signature: showing it makes Git run the program the repository names.
        commit(root, 'feat: sum (T001)', {'src/sum.py': 'x = 2\n', 'tests/test_sum.py': 'pass\n'})
        head = git(root, 'cat-file', 'commit', 'HEAD')
        tree, rest = head.split('\n', 1)
        headers, message = rest.split('\n\n', 1)
        signed = '\n'.join([tree, *headers.split('\n'),
                            'gpgsig -----BEGIN PGP SIGNATURE-----', ' x', ' -----END PGP SIGNATURE-----',
                            '', message]) + '\n'
        made = subprocess.run(['git', '-C', str(root), 'hash-object', '-t', 'commit', '-w', '--stdin'],
                              input=signed.encode('utf-8'), check=True, capture_output=True).stdout.decode().strip()
        git(root, 'update-ref', 'HEAD', made)
        for key, value in (('log.showSignature', 'true'), ('gpg.program', helper.as_posix())):
            git(root, 'config', key, value)
        git(root, 'log', '-1')
        self.assertTrue(marker.exists(), 'the trap itself does not work, the test would prove nothing')
        marker.unlink()
        rules.check(root, since)
        self.assertFalse(marker.exists())

    def test_a_sound_project_passes(self):
        root = repository(SOUND)
        since = git(root, 'rev-parse', 'HEAD')
        commit(root, 'feat: sum (T001)', {'src/sum.py': 'x = 2\n', 'tests/test_sum.py': 'pass\n'})
        self.assertEqual(rules.check(root, since), [])

    def test_a_specification_must_exist_and_say_how_it_is_accepted(self):
        root = repository({'specs/001-sum/spec.md': '# Sum\n', 'specs/002-other/tasks.md': '- [ ] T002 in a/b.py\n'})
        found = rules.check(root)
        self.assertIn('001-sum : aucun critère d’acceptation', found)
        self.assertIn('001-sum : tasks.md absent', found)
        self.assertIn('002-other : spec.md absent', found)

    def test_a_task_names_what_it_changes(self):
        root = repository(dict(SOUND, **{'specs/001-sum/tasks.md': '- [ ] T001 Make it better\n'}))
        self.assertIn('001-sum T001 : aucun fichier nommé, donc rien de mesurable', rules.check(root))

    def test_code_comes_with_its_test_and_its_task(self):
        root = repository(SOUND)
        since = git(root, 'rev-parse', 'HEAD')
        commit(root, 'feat: sum (T001)', {'src/sum.py': 'x = 2\n'})
        commit(root, 'fix: typo', {'src/sum.py': 'x = 3\n', 'tests/test_sum.py': 'pass\n'})
        commit(root, 'docs: words', {'README.md': 'hello\n'})
        found = rules.check(root, since)
        self.assertEqual([f.split(' : ', 1)[1] for f in found], ['code sans essai', 'aucune tâche citée'])


    def test_a_project_without_any_specification_does_not_pass(self):
        self.assertEqual(rules.check(repository({'src/sum.py': 'x = 2\n'})), ['aucune spécification dans specs/'])

    def test_the_task_a_commit_cites_exists(self):
        root = repository(SOUND)
        since = git(root, 'rev-parse', 'HEAD')
        commit(root, 'feat: sum (T999)', {'src/sum.py': 'x = 2\n', 'tests/test_sum.py': 'pass\n'})
        self.assertEqual([f.split(' : ', 1)[1] for f in rules.check(root, since)], ['tâche inconnue T999'])

    def test_removing_a_test_is_not_bringing_one(self):
        root = repository(dict(SOUND, **{'tests/test_sum.py': 'pass\n'}))
        since = git(root, 'rev-parse', 'HEAD')
        (root / 'tests/test_sum.py').unlink()
        commit(root, 'feat: sum (T001)', {'src/sum.py': 'x = 2\n'})
        self.assertEqual([f.split(' : ', 1)[1] for f in rules.check(root, since)], ['code sans essai'])

    def test_renaming_a_test_as_it_is_brings_none(self):
        root = repository(dict(SOUND, **{'tests/test_sum.py': 'pass\n'}))
        since = git(root, 'rev-parse', 'HEAD')
        git(root, 'mv', 'tests/test_sum.py', 'tests/test_other.py')
        commit(root, 'feat: sum (T001)', {'src/sum.py': 'x = 2\n'})
        self.assertEqual([f.split(' : ', 1)[1] for f in rules.check(root, since)], ['code sans essai'])

    def test_a_project_in_a_folder_of_a_repository_is_checked_on_its_commits_only(self):
        root = repository({'sub/' + name: text for name, text in SOUND.items()})
        since = git(root, 'rev-parse', 'HEAD')
        commit(root, 'feat: elsewhere (T500)', {'other/a.py': 'x = 1\n'})
        self.assertEqual(rules.check(root / 'sub', since), [])
        # The folders above the project do not make its code a test.
        commit(root, 'feat: sum (T001)', {'sub/src/sum.py': 'x = 2\n'})
        self.assertEqual([f.split(' : ', 1)[1] for f in rules.check(root / 'sub', since)], ['code sans essai'])

    def test_a_name_git_would_escape_is_still_seen(self):
        root = repository(SOUND)
        since = git(root, 'rev-parse', 'HEAD')
        commit(root, 'feat: sum (T001)', {'src/été.py': 'x = 2\n'})
        self.assertEqual([f.split(' : ', 1)[1] for f in rules.check(root, since)], ['code sans essai'])


if __name__ == '__main__':
    unittest.main()
