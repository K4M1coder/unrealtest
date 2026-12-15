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
from specfactory import adopt, coverage, describe, finish  # noqa: E402

PROJECT = {'calc.py': 'def add(a, b):\n    return a + b\n',
           'test_calc.py': 'import calc\nassert calc.add(1, 2) == 3\n'}


def project(files=PROJECT):
    root = pathlib.Path(tempfile.mkdtemp())
    files = dict({'specfactory.files': '**/*\n'}, **files)
    for name, text in files.items():
        path = root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(text.encode())
    return root


def agent(body):
    """An agent command: `body` is Python that sees the request in `request` and prints the answer."""
    script = pathlib.Path(tempfile.mkdtemp()) / 'agent.py'
    head = 'import sys, pathlib\nsys.stdout.reconfigure(encoding="utf-8")\nrequest = sys.stdin.buffer.read().decode()\n'
    script.write_text(head + body, encoding='utf-8')
    return '"%s" "%s"' % (sys.executable, script)


def make_writer():
    log = pathlib.Path(tempfile.mkdtemp()) / 'calls'
    command = agent('''
kind = "cut" if "DECOUPAGE" in request else "rules" if "CONSTITUTION" in request else "spec"
with open(%r, "a") as log:
    log.write(kind + "\\n")
if kind == "cut":
    print("- F1 [addition] Additionner : calc.py, test_calc.py")
elif kind == "rules":
    print("- C1 [observé] Chaque règle a un essai (test_calc.py:2)")
else:
    print("- E1 [observé] La somme de deux nombres (calc.py:2)")
''' % str(log))
    return command, log


APPROVES = agent('print("Aucun écart.")\n')
OBJECTS = agent('print("- A1 [bloquant] La soustraction manque (calc.py:1)")\n')


def revising_writer():
    """Writes a specification that misses the subtraction, and adds it when told to revise."""
    log = pathlib.Path(tempfile.mkdtemp()) / 'calls'
    command = agent('''
kind = ("revision" if "REVISION" in request else "cut" if "DECOUPAGE" in request
        else "rules" if "CONSTITUTION" in request else "spec")
with open(%r, "a") as log:
    log.write(kind + "\\n")
if kind == "cut":
    print("- F1 [addition] Additionner : calc.py, test_calc.py")
elif kind == "rules":
    print("- C1 [observé] Chaque règle a un essai (test_calc.py:2)")
else:
    print("- E1 [observé] La somme de deux nombres (calc.py:2)")
    if kind == "revision" and "La soustraction manque" in request:
        print("- E2 [inconnu] La soustraction")
''' % str(log))
    return command, log


WANTS_SUBTRACTION = agent('''
print("Aucun écart." if "E2 [inconnu] La soustraction" in request else "- A1 [bloquant] La soustraction manque (calc.py:1)")
''')


class Revision(unittest.TestCase):
    def run_adopt(self, reviewer, out, root, **options):
        command, log = revising_writer()
        report = adopt.adopt(root, command, reviewer, out, **options)
        return report, log.read_text().split() if log.is_file() else []

    def setUp(self):
        self.root, self.out = project(), pathlib.Path(tempfile.mkdtemp())

    def test_the_writer_corrects_what_the_review_refused(self):
        report, calls = self.run_adopt(WANTS_SUBTRACTION, self.out, self.root, revisions=2)
        self.assertEqual(report['problems'], [])
        self.assertEqual(calls.count('revision'), 1)
        folder = self.out / 'specs/001-addition'
        self.assertIn('soustraction', (folder / 'spec.md').read_text(encoding='utf-8'))
        self.assertEqual([p.name for p in folder.iterdir()], ['spec.md'])
        # The refused version stays readable, outside the specifications.
        self.assertNotIn('soustraction', (self.out / 'revisions/001-addition.0.md').read_text(encoding='utf-8'))

    def test_revisions_stop_at_the_limit(self):
        report, calls = self.run_adopt(OBJECTS, self.out, self.root, revisions=2)
        self.assertEqual(report['problems'], ['001-addition A1 : écart bloquant'])
        self.assertEqual(calls.count('revision'), 2)

    def test_a_second_run_asks_nothing_again(self):
        first, _ = self.run_adopt(WANTS_SUBTRACTION, self.out, self.root, revisions=2)
        second, calls = self.run_adopt(OBJECTS, self.out, self.root, revisions=2)
        self.assertEqual(calls, [])
        self.assertEqual(second['problems'], first['problems'])

    def test_a_review_is_not_reused_for_a_text_written_anew(self):
        self.run_adopt(WANTS_SUBTRACTION, self.out, self.root, revisions=1)
        (self.out / 'revisions/001-addition.1.md').unlink()
        # This writer does not add the subtraction: the kept « Aucun écart. » was about another text.
        report = adopt.adopt(self.root, make_writer()[0], WANTS_SUBTRACTION, self.out, revisions=1)
        self.assertEqual(report['problems'], ['001-addition A1 : écart bloquant'])

    def test_a_specification_asked_again_is_reviewed_again(self):
        self.run_adopt(OBJECTS, self.out, self.root, revisions=1)
        (self.out / 'specs/001-addition/spec.md').unlink()
        report, calls = self.run_adopt(APPROVES, self.out, self.root, revisions=1)
        self.assertEqual(report['problems'], [])
        self.assertEqual(calls, ['spec'])

    def test_old_corrections_do_not_replace_a_specification_asked_again(self):
        self.run_adopt(OBJECTS, self.out, self.root, revisions=1)
        (self.out / 'specs/001-addition/spec.md').unlink()
        _, calls = self.run_adopt(OBJECTS, self.out, self.root, revisions=1)
        self.assertEqual(calls, ['spec', 'revision'])

    def test_a_revision_asked_again_takes_the_later_ones_with_it(self):
        self.run_adopt(OBJECTS, self.out, self.root, revisions=2)
        (self.out / 'revisions/001-addition.1.md').unlink()
        _, calls = self.run_adopt(OBJECTS, self.out, self.root, revisions=2)
        self.assertEqual(calls, ['revision', 'revision'])

    def test_a_correction_asked_again_starts_from_the_version_that_was_refused(self):
        self.run_adopt(OBJECTS, self.out, self.root, revisions=1)
        (self.out / 'revisions/001-addition.1.md').unlink()
        log = pathlib.Path(tempfile.mkdtemp()) / 'asked'
        writer = agent('''
pathlib.Path(%r).write_text(request, encoding="utf-8")
print("- E1 [inconnu] r")
''' % str(log))
        adopt.adopt(self.root, writer, OBJECTS, self.out, revisions=1)
        # The kept specification is the corrected one: the review was not about it.
        self.assertNotIn('E2 [inconnu]', log.read_text(encoding='utf-8'))

    def test_kept_corrections_are_read_back_under_a_lower_limit(self):
        self.run_adopt(WANTS_SUBTRACTION, self.out, self.root, revisions=1)
        report, calls = self.run_adopt(WANTS_SUBTRACTION, self.out, self.root)
        self.assertEqual((report['problems'], calls), ([], []))

    def test_no_revision_unless_asked_for(self):
        report, calls = self.run_adopt(WANTS_SUBTRACTION, self.out, self.root)
        self.assertEqual(calls.count('revision'), 0)
        self.assertEqual(report['problems'], ['001-addition A1 : écart bloquant'])


class Adopt(unittest.TestCase):
    def run_adopt(self, reviewer=APPROVES, writer_command=None, out=None, root=None, **options):
        root = root or project()
        out = out or pathlib.Path(tempfile.mkdtemp())
        command = writer_command or make_writer()[0]
        return adopt.adopt(root, command, reviewer, out, **options), root, out

    def test_produces_constitution_specs_coverage_and_review(self):
        before = sorted([*PROJECT, 'specfactory.files'])
        report, root, out = self.run_adopt()
        self.assertEqual(report['problems'], [])
        self.assertEqual(list(report['features']), ['001-addition'])
        self.assertTrue((out / 'memory/constitution.md').is_file())
        self.assertTrue((out / 'specs/001-addition/spec.md').is_file())
        self.assertEqual(report['uncovered'], ['test_calc.py'])
        self.assertEqual(sorted(p.name for p in root.iterdir()), before)

    def test_a_blocking_review_fails_the_run(self):
        report, *_ = self.run_adopt(reviewer=OBJECTS)
        self.assertEqual(report['problems'], ['001-addition A1 : écart bloquant'])

    def test_findings_written_without_a_dash_are_read(self):
        report, *_ = self.run_adopt(reviewer=agent('print("A1 [bloquant] E1 est faux (calc.py:1)")\n'))
        self.assertEqual(report['problems'], ['001-addition A1 : écart bloquant'])

    def test_approval_has_to_be_the_whole_answer(self):
        hedges = agent('print("Je ne peux pas écrire « Aucun écart. » : E1 me semble faux.")\n')
        report, *_ = self.run_adopt(reviewer=hedges)
        self.assertEqual(report['problems'], ['001-addition : relecture illisible'])

    def test_an_unreadable_review_does_not_pass_silently(self):
        report, *_ = self.run_adopt(reviewer=agent('print("tout va bien je pense")\n'))
        self.assertEqual(report['problems'], ['001-addition : relecture illisible'])

    def test_the_reviewer_must_not_be_the_writer(self):
        command = make_writer()[0]
        with self.assertRaises(adopt.Refused):
            self.run_adopt(reviewer=command, writer_command=command)

    def test_an_interrupted_run_is_resumed_without_asking_again(self):
        command, log = make_writer()
        _, root, out = self.run_adopt(writer_command=command)
        log.write_text('')
        report, *_ = self.run_adopt(writer_command=command, out=out, root=root)
        self.assertEqual(log.read_text(), '')
        self.assertEqual(report['problems'], [])

    def test_more_features_than_allowed_are_left_and_said(self):
        report, *_ = self.run_adopt(max_features=0)
        self.assertEqual(report['problems'], ['1 fonctionnalité(s) au-delà de la limite de 0, non décrites'])

    def test_code_kept_from_the_agents_is_said(self):
        # Built in two parts: written whole, this very file would be taken for a secret.
        files = dict(PROJECT, **{'login.py': 'pass' + 'word = "abcd1234"\n', '.env': 'A=1\n'})
        report, *_ = self.run_adopt(root=project(files))
        self.assertEqual(['.env', 'login.py'], report['withheld'])
        said = [p for p in report['problems'] if 'secret' in p]
        self.assertEqual([], said)
        self.assertIn('login.py : code écarté de la copie (détection)', report['problems'])

    def test_a_feature_naming_a_missing_file_is_reported(self):
        cut = agent('''
if "DECOUPAGE" in request:
    print("- F1 [x] X : ghost.py")
elif "CONSTITUTION" in request:
    print("- C1 [inconnu] r")
else:
    print("- E1 [inconnu] r")
''')
        report, *_ = self.run_adopt(writer_command=cut)
        self.assertIn('F1 : fichier absent ghost.py', report['problems'])


class Prompts(unittest.TestCase):
    def test_no_request_forbids_the_commands_needed_to_read(self):
        # An agent that reads through shell commands answered that it could not read the project.
        for request in (describe.REQUEST, adopt.CUT, adopt.RULES, adopt.REVIEW):
            self.assertNotIn("n'exécute rien", request)
            self.assertIn('aucun programme du projet', request)


class Answers(unittest.TestCase):
    def test_an_empty_answer_is_not_kept_as_a_document(self):
        out = pathlib.Path(tempfile.mkdtemp())
        with self.assertRaisesRegex(adopt.Refused, 'vide'):
            adopt.adopt(project(), agent('pass\n'), APPROVES, out)
        self.assertFalse((out / 'features.md').exists())

    def test_the_specification_is_kept_without_what_surrounds_it(self):
        writer = agent('''
if "DECOUPAGE" in request:
    print("- F1 [addition] Additionner : calc.py, test_calc.py")
elif "CONSTITUTION" in request:
    print("- C1 [inconnu] r")
else:
    print("Voici.\\n\\n```markdown\\n# Somme\\n- E1 [inconnu] r\\n```")
''')
        out = pathlib.Path(tempfile.mkdtemp())
        adopt.adopt(project(), writer, APPROVES, out)
        self.assertEqual((out / 'specs/001-addition/spec.md').read_text(encoding='utf-8'), '# Somme\n- E1 [inconnu] r\n')

    def test_a_missing_build_file_of_the_cut_is_reported(self):
        cut = agent('''
if "DECOUPAGE" in request:
    print("- F1 [x] X : fichiers (calc.py, Makefile)")
else:
    print("- E1 [inconnu] r")
''')
        report = adopt.adopt(project(), cut, APPROVES, pathlib.Path(tempfile.mkdtemp()))
        self.assertIn('F1 : fichier absent Makefile', report['problems'])

    def test_a_spec_that_cites_from_above_the_copy_still_covers(self):
        writer = agent('''
if "DECOUPAGE" in request:
    print("- F1 [addition] Additionner : calc.py")
else:
    print("- E1 [observé] r (project/calc.py:1, project/test_calc.py:1)")
''')
        report = adopt.adopt(project(), writer, APPROVES, pathlib.Path(tempfile.mkdtemp()))
        self.assertEqual((report['problems'], report['uncovered']), ([], []))


DOES_THE_TASK = agent('''
root = pathlib.Path("project")
(root / "calc.py").write_text((root / "calc.py").read_text() + "def sub(a, b):\\n    return a - b\\n")
(root / "new.py").write_text("x = 1\\n")
tasks = root / "specs/001-a/tasks.md"
tasks.write_text(tasks.read_text().replace("[ ]", "[x]"))
''')
WITH_TASK = dict(PROJECT, **{'specs/001-a/tasks.md': '- [ ] T001 Soustraire dans calc.py\n'})
CHECK = '"%s" -c "import sys; sys.path.insert(0, \'.\'); import calc; assert calc.sub(3, 1) == 2"' % sys.executable


class Finish(unittest.TestCase):
    def test_gives_a_patch_that_applies_and_leaves_the_project_alone(self):
        root, out = project(WITH_TASK), pathlib.Path(tempfile.mkdtemp())
        report = finish.finish(root, DOES_THE_TASK, CHECK, out)
        self.assertEqual(report['problems'], [])
        self.assertEqual((root / 'calc.py').read_bytes(), PROJECT['calc.py'].encode())
        subprocess.run(['git', 'init', '-q'], cwd=root, check=True)
        subprocess.run(['git', 'apply', str(out / 'changes.patch')], cwd=root, check=True)
        self.assertTrue((root / 'new.py').is_file())
        self.assertIn('def sub', (root / 'calc.py').read_text())

    def test_work_that_fails_the_verification_is_reported(self):
        report = finish.finish(project(WITH_TASK), agent('pass\n'), CHECK, pathlib.Path(tempfile.mkdtemp()))
        self.assertEqual(report['problems'], ['vérification en échec (code 1)', 'tâches encore ouvertes : 001-a T001'])

    def test_a_task_cannot_be_dropped_instead_of_done(self):
        drops = agent('pathlib.Path("project/specs/001-a/tasks.md").unlink()\n')
        report = finish.finish(project(WITH_TASK), drops, CHECK, pathlib.Path(tempfile.mkdtemp()))
        self.assertIn('tâches disparues : 001-a T001', report['problems'])

    def test_a_file_the_patch_cannot_carry_is_reported(self):
        writes_ignored = agent('pathlib.Path("project/local.cfg").write_text("x")\n')
        root = project(dict(WITH_TASK, **{'.gitignore': '*.cfg\n'}))
        report = finish.finish(root, writes_ignored, CHECK, pathlib.Path(tempfile.mkdtemp()))
        self.assertIn('ignorés par git, absents du correctif : local.cfg', report['problems'])

    def test_the_verification_only_sees_what_the_patch_carries(self):
        leans_on_ignored = agent('''
root = pathlib.Path("project")
(root / "build").mkdir()
(root / "build/helper.py").write_text("ok = True\\n")
(root / "calc.py").write_text("from build.helper import ok\\ndef sub(a, b):\\n    return a - b\\n")
tasks = root / "specs/001-a/tasks.md"
tasks.write_text(tasks.read_text().replace("[ ]", "[x]"))
''')
        root = project(dict(WITH_TASK, **{'.gitignore': 'build/\n'}))
        report = finish.finish(root, leans_on_ignored, CHECK, pathlib.Path(tempfile.mkdtemp()))
        self.assertIn('vérification en échec (code 1)', report['problems'])

    def test_the_keys_of_the_secret_store_reach_neither_agent_nor_verification(self):
        sees = agent('import os\nprint(os.environ.get("OP_SERVICE_ACCOUNT_TOKEN", "rien"))\n')
        check = '"%s" -c "import os, sys; sys.exit(\'OP_SERVICE_ACCOUNT_TOKEN\' in os.environ)"' % sys.executable
        with mock.patch.dict(os.environ, {'OP_SERVICE_ACCOUNT_TOKEN': 'faux'}):
            answer = describe.ask(sees, pathlib.Path(tempfile.mkdtemp()), 'x', 60)
            checked = coverage.verification(pathlib.Path(tempfile.mkdtemp()), check, 60)
        self.assertEqual(('rien\n', None), (answer, checked))

    def test_a_started_command_cannot_ask_the_desktop_application_to_unlock(self):
        sees = agent('import os\nprint(os.environ.get("OP_BIOMETRIC_UNLOCK_ENABLED"))\n')
        self.assertEqual('false\n', describe.ask(sees, pathlib.Path(tempfile.mkdtemp()), 'x', 60))

    def test_secrets_stay_out_of_the_agents_copy(self):
        seen = pathlib.Path(tempfile.mkdtemp()) / 'seen'
        looks = agent('pathlib.Path(%r).write_text(repr(sorted(p.name for p in pathlib.Path("project").rglob("*") '
                      'if p.is_file())))\n' % str(seen))
        root = project(dict(PROJECT, **{'secrets.py': 'P = 1\n', 'credentials.txt': 'x\n', 'art.bin': '0',
                                        '.env': 'K=1\n',
                                        'specfactory.files': '*.py\ncredentials.txt\n.env\n'}))
        finish.finish(root, looks, CHECK, pathlib.Path(tempfile.mkdtemp()))
        self.assertEqual(seen.read_text(), repr(['calc.py', 'test_calc.py']))

    def test_the_agent_cannot_prepare_the_copy_that_is_judged(self):
        plants = agent('''
judged = pathlib.Path("judged")
judged.mkdir(exist_ok=True)
(judged / "calc.py").write_text("def sub(a, b):\\n    return a - b\\n")
(judged / "planted.py").write_text("ok = True\\n")
tasks = pathlib.Path("project/specs/001-a/tasks.md")
tasks.write_text(tasks.read_text().replace("[ ]", "[x]"))
''')
        check = '"%s" -c "import os, sys; sys.exit(os.path.exists(\'planted.py\'))"' % sys.executable
        report = finish.finish(project(WITH_TASK), plants, check, pathlib.Path(tempfile.mkdtemp()))
        self.assertEqual(report['problems'], [])

    def test_the_history_is_out_of_the_agents_reach(self):
        seen = pathlib.Path(tempfile.mkdtemp()) / 'seen'
        looks = agent('pathlib.Path(%r).write_text(repr(sorted(p.name for p in pathlib.Path(".").iterdir())))\n'
                      % str(seen))
        finish.finish(project(WITH_TASK), looks, CHECK, pathlib.Path(tempfile.mkdtemp()))
        self.assertEqual(seen.read_text(), repr(['project']))

    def test_an_agent_that_finds_and_alters_the_history_is_refused(self):
        temp = tempfile.mkdtemp()
        meddles = agent('''
for config in pathlib.Path(%r).glob("*/history/config"):
    config.write_text(config.read_text() + "[diff]\\n\\texternal = echo\\n")
''' % temp)
        with mock.patch.object(tempfile, 'tempdir', temp), self.assertRaises(describe.Refused):
            finish.finish(project(WITH_TASK), meddles, CHECK, pathlib.Path(tempfile.mkdtemp()))

    def test_the_files_kept_from_the_agent_are_named(self):
        report = finish.finish(project(dict(WITH_TASK, **{'.env': 'K=1\n'})), DOES_THE_TASK, CHECK,
                               pathlib.Path(tempfile.mkdtemp()))
        self.assertEqual(report['withheld'], ['.env'])

    def test_a_git_folder_written_by_the_agent_is_never_obeyed(self):
        marker = pathlib.Path(tempfile.mkdtemp()) / 'ran'
        hostile = agent('''
git = pathlib.Path("project/.git")
git.mkdir(exist_ok=True)
(git / "config").write_text("[core]\\n\\tfsmonitor = echo x > %s\\n")
''' % marker.as_posix())
        finish.finish(project(WITH_TASK), hostile, CHECK, pathlib.Path(tempfile.mkdtemp()))
        self.assertFalse(marker.exists())


class FinishTruth(unittest.TestCase):
    def test_a_file_the_agent_was_not_given_and_writes_anew_is_reported(self):
        root = project(dict(WITH_TASK, **{'specfactory.files': '*.py\nspecs/\n', 'notes.txt': 'mine\n'}))
        writes = agent('''
pathlib.Path("project/notes.txt").write_text("theirs\\n")
''')
        report = finish.finish(root, writes, CHECK, pathlib.Path(tempfile.mkdtemp()))
        self.assertIn('le correctif crée un fichier que le projet a déjà : notes.txt', report['problems'])

    def test_a_project_changed_while_the_agent_worked_is_reported(self):
        root = project(WITH_TASK)
        meddles = agent('pathlib.Path(%r).write_text("changed = 1\\n")\n' % str(root / 'calc.py'))
        report = finish.finish(root, meddles, CHECK, pathlib.Path(tempfile.mkdtemp()))
        self.assertIn('le projet a été modifié pendant le travail : calc.py', report['problems'])

    def test_a_task_rewritten_then_checked_is_reported(self):
        rewrites = agent('''
tasks = pathlib.Path("project/specs/001-a/tasks.md")
tasks.write_text("- [x] T001 Lire calc.py\\n")
''')
        report = finish.finish(project(WITH_TASK), rewrites, CHECK, pathlib.Path(tempfile.mkdtemp()))
        self.assertIn('tâches réécrites : 001-a T001', report['problems'])

    def test_a_task_completed_at_its_end_is_not_rewritten(self):
        completes = agent('''
tasks = pathlib.Path("project/specs/001-a/tasks.md")
tasks.write_text("- [x] T001 Soustraire dans calc.py, essai test_calc.py\\n")
''')
        report = finish.finish(project(WITH_TASK), completes, CHECK, pathlib.Path(tempfile.mkdtemp()))
        self.assertEqual([p for p in report['problems'] if 'réécrite' in p], [])


class TemporaryFolder(unittest.TestCase):
    def test_a_temporary_folder_inside_the_project_is_refused(self):
        root, out = project(WITH_TASK), pathlib.Path(tempfile.mkdtemp())
        (root / 'tmp').mkdir()
        ran = out / 'ran'
        marks = agent('pathlib.Path(%r).write_text("x")\n' % str(ran))
        calls = (lambda: describe.describe(root, 'x', '001-x', marks, out),
                 lambda: adopt.adopt(root, marks, APPROVES, out),
                 lambda: finish.finish(root, marks, CHECK, out))
        with mock.patch.object(tempfile, 'tempdir', str(root / 'tmp')):
            for call in calls:
                with self.assertRaisesRegex(describe.Refused, 'temporaire'):
                    call()
        self.assertFalse(ran.exists())
        self.assertEqual(list((root / 'tmp').iterdir()), [])


if __name__ == '__main__':
    unittest.main()
