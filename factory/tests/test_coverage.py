"""python -m unittest discover -s tests   (from the factory folder)"""
import os
import pathlib
import subprocess
import sys
import tempfile
import unittest
from unittest import mock

HERE = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(HERE))
from specfactory import coverage  # noqa: E402

PASSES = '"%s" -c "raise SystemExit(0)"' % sys.executable
FAILS = '"%s" -c "raise SystemExit(3)"' % sys.executable


def project(tasks='', spec='', files=('src/app.py', 'src/lost.py', 'tests/test_app.py')):
    root = pathlib.Path(tempfile.mkdtemp())
    content = {name: 'pass\n' for name in files}
    content['specs/001-thing/spec.md'] = spec
    content['specs/001-thing/tasks.md'] = tasks
    for name, text in content.items():
        path = root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding='utf-8')
    return root


class Coverage(unittest.TestCase):
    def test_each_code_file_is_covered_or_listed(self):
        report = coverage.check(project(spec='Voir `src/app.py:12` et [essai](tests/test_app.py).'))
        self.assertEqual(report['features']['001-thing']['source'], ['src/app.py'])
        self.assertEqual(report['features']['001-thing']['test'], ['tests/test_app.py'])
        self.assertEqual(report['uncovered'], ['src/lost.py'])

    def test_a_folder_mention_covers_nothing(self):
        report = coverage.check(project(spec='Tout est dans src/ et tests/.'))
        self.assertEqual(report['uncovered'], ['src/app.py', 'src/lost.py', 'tests/test_app.py'])

    def test_a_backslash_path_counts(self):
        report = coverage.check(project(spec='src\\app.py.'))
        self.assertNotIn('src/app.py', report['uncovered'])


class TaskTruth(unittest.TestCase):
    def problems(self, line, verify=PASSES):
        return coverage.check(project(tasks=line + '\n'), verify=verify)['problems']

    def test_a_checked_task_with_its_file_and_a_passing_check_is_true(self):
        self.assertEqual(self.problems('- [x] T001 Ecrire src/app.py'), [])

    def test_an_open_task_needs_nothing(self):
        self.assertEqual(self.problems('- [ ] T001 Ecrire src/absent.py', verify=None), [])

    def test_a_checked_task_without_a_file_is_refused(self):
        self.assertEqual(self.problems('- [x] T001 Tout finir'),
                         ['001-thing T001 : cochée sans fichier'])

    def test_a_checked_task_naming_a_missing_file_is_refused(self):
        self.assertEqual(self.problems('- [X] T001 [P] [US1] Ecrire src/absent.py et src/app.py'),
                         ['001-thing T001 : fichier absent src/absent.py'])

    def test_a_file_outside_the_project_is_absent(self):
        self.assertEqual(self.problems('- [x] T001 Ecrire ../ailleurs.py'),
                         ['001-thing T001 : fichier absent ../ailleurs.py'])

    def test_a_missing_file_at_the_root_is_refused_too(self):
        self.assertEqual(self.problems('- [x] T001 Ecrire src/app.py et manifest.json'),
                         ['001-thing T001 : fichier absent manifest.json'])

    def test_a_library_name_or_the_short_name_of_a_file_is_not_missing(self):
        self.assertEqual(self.problems('- [x] T001 Servir src/app.py (app.py) avec Node.js'), [])

    def test_the_short_name_of_a_file_is_enough(self):
        self.assertEqual(self.problems('- [x] T001 Ecrire app.py'), [])

    def test_without_a_verification_nothing_may_be_checked(self):
        self.assertEqual(self.problems('- [x] T001 Ecrire src/app.py', verify=None),
                         ['001-thing T001 : aucune vérification lancée'])

    def test_a_failing_verification_refutes_every_checked_task(self):
        self.assertEqual(self.problems('- [x] T001 Ecrire src/app.py', verify=FAILS),
                         ['001-thing T001 : vérification en échec (code 3)'])


class Verification(unittest.TestCase):
    @unittest.skipUnless(os.name == 'nt', 'cmd.exe looks in the current folder first')
    def test_a_file_of_the_project_cannot_stand_in_for_the_test_command(self):
        root = project(files=())
        (root / 'zzcheck.bat').write_text('@exit /b 0\n')
        with mock.patch.dict(os.environ):
            os.environ.pop('NODEFAULTCURRENTDIRECTORYINEXEPATH', None)
            self.assertIsNotNone(coverage.verification(root, 'zzcheck', 60))


class CommandLine(unittest.TestCase):
    def run_check(self, root, out, *extra):
        return subprocess.run([sys.executable, '-m', 'specfactory', 'check', str(root), '--out', str(out), *extra],
                              cwd=HERE, capture_output=True)

    def test_exit_code_and_report_outside_the_project(self):
        root = project(tasks='- [x] T001 Ecrire src/app.py\n')
        out = pathlib.Path(tempfile.mkdtemp()) / 'r.json'
        self.assertEqual(self.run_check(root, out).returncode, 1)
        self.assertTrue(out.is_file())
        self.assertEqual(self.run_check(root, out, '--verify', PASSES).returncode, 0)
        self.assertNotEqual(self.run_check(root, root / 'r.json').returncode, 0)
        self.assertFalse((root / 'r.json').exists())


if __name__ == '__main__':
    unittest.main()
