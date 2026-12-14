"""R70: agents receive the designated files only; the cases that come up are evaluated, the user decides."""
import json
import pathlib
import shutil
import sys
import tempfile
import unittest
from unittest import mock

HERE = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(HERE))
from specfactory import adopt, describe, designation, evaluation, finish, inventory  # noqa: E402

# Built in two parts: written whole, this very file would be taken for a secret.
LOGIN = 'pass' + 'word = "abcd1234"'


def project(files, listed=None):
    root = pathlib.Path(tempfile.mkdtemp())
    if listed is not None:
        files = dict(files, **{designation.LIST: '\n'.join(listed) + '\n'})
    for name, text in files.items():
        path = root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(text.encode('utf-8'))
    return root


def agent(body):
    script = pathlib.Path(tempfile.mkdtemp()) / 'agent.py'
    head = ('import os, sys, pathlib\nsys.stdout.reconfigure(encoding="utf-8")\n'
            'request = sys.stdin.buffer.read().decode()\n')
    script.write_text(head + body, encoding='utf-8')
    return '"%s" "%s"' % (sys.executable, script)


def empty():
    return pathlib.Path(tempfile.mkdtemp())


def paths(cases):
    return [case['path'] for case in cases]


class List(unittest.TestCase):
    def test_patterns(self):
        self.assertTrue(designation.matches('src/a.py', ['src/*.py']))
        self.assertFalse(designation.matches('src/x/a.py', ['src/*.py']))
        for name in ('src/a.py', 'src/x/a.py'):
            self.assertTrue(designation.matches(name, ['src/**/*.py']), name)
        self.assertTrue(designation.matches('src/x/a.bin', ['src/']))
        self.assertFalse(designation.matches('other/src/a.py', ['src/']))

    def test_without_a_list_or_with_one_leading_outside_nothing_is_read(self):
        for root in (project({'a.py': '1'}), project({'a.py': '1'}, ['../x']), project({'a.py': '1'}, ['C:/x']),
                     project({'a.py': '1'}, ['/etc/x'])):
            with self.assertRaises(describe.Refused):
                designation.patterns(root)

    def test_comments_are_not_patterns(self):
        self.assertEqual(designation.patterns(project({}, ['# code', '', 'src\\a.py'])), ['src/a.py'])

    def test_a_first_list_is_proposed_and_never_replaced(self):
        root = project({'a.py': '1', 'test_a.py': '1', 'README.md': 'r', 'conf.ini': 'x=1', '.gitignore': 'x\n',
                        '.env': 'K=1', 'art.bin': '0', 'docs/shot.png': '0'})
        self.assertEqual(designation.propose(root), 5)
        self.assertEqual(designation.patterns(root), ['.gitignore', 'README.md', 'a.py', 'conf.ini', 'test_a.py'])
        with self.assertRaises(describe.Refused):
            designation.propose(root)


class Cases(unittest.TestCase):
    def test_code_left_out_of_the_list_is_a_case_and_nothing_else_is(self):
        root = project({'a.py': '1', 'lost.py': '1', '.env': 'K=1', 'notes.md': 'n'}, ['a.py'])
        names, cases, withheld = designation.select(root)
        self.assertEqual((names, paths(cases), withheld), (['a.py'], ['lost.py'], ['.env']))
        self.assertEqual(cases[0]['why'], 'non désigné')

    def test_a_case_names_the_rule_and_the_line_and_carries_no_text_of_the_file(self):
        names, cases, _ = designation.select(project({'login.py': 'x = 1\n# soleil ' + LOGIN + '\n'}, ['login.py']))
        self.assertEqual((names, paths(cases)), ([], ['login.py']))
        self.assertEqual((cases[0]['why'], cases[0]['rule'], cases[0]['line']),
                         ('détection', 'valeur entre guillemets', 2))
        for text in ('soleil', 'abcd1234', 'password'):
            self.assertNotIn(text, json.dumps(cases))

    def test_a_gitlab_token_is_held_back(self):
        token = 'GITLAB_PAT = "gl' + 'pat-' + 'abcdefghij0123456789"'
        names, cases, withheld = designation.select(project({'client.py': token + '\n'}, ['client.py']))
        self.assertEqual((names, paths(cases), withheld), ([], ['client.py'], ['client.py']))

    def test_an_exception_holds_until_the_file_changes(self):
        root = project({'login.py': LOGIN + '\n'}, ['login.py'])
        designation.decide(root, 'login.py', True, 'essai')
        self.assertEqual(designation.select(root)[:2], (['login.py'], []))
        (root / 'login.py').write_text(LOGIN + '\nx = 1\n', encoding='utf-8')
        self.assertEqual(paths(designation.select(root)[1]), ['login.py'])

    def test_an_exception_survives_a_change_of_line_endings_only(self):
        root = project({'login.py': LOGIN + '\n'}, ['login.py'])
        designation.decide(root, 'login.py', True, 'essai')
        (root / 'login.py').write_bytes((LOGIN + '\r\n').encode())
        self.assertEqual(designation.select(root)[:2], (['login.py'], []))
        target = empty() / 'copy'
        designation.copy(root, target)
        self.assertEqual((target / 'login.py').read_bytes(), (LOGIN + '\r\n').encode())

    def test_a_refusal_keeps_the_file_out_and_stops_asking(self):
        root = project({'login.py': LOGIN + '\n'}, ['login.py'])
        designation.decide(root, 'login.py', False, 'vrai secret')
        self.assertEqual(designation.select(root), ([], [], ['login.py']))

    def test_what_is_delivered_is_what_was_inspected(self):
        root = project({'a.py': '1', 'login.py': LOGIN + '\n'}, ['a.py'])
        copy = shutil.copyfile

        def swapped_just_before(source, target):
            pathlib.Path(source).write_bytes((root / 'login.py').read_bytes())
            return copy(source, target)

        target = empty() / 'copy'
        with mock.patch.object(shutil, 'copyfile', swapped_just_before), self.assertRaises(describe.Refused):
            designation.copy(root, target)
        self.assertEqual([p.name for p in target.rglob('*') if p.is_file()], [])

    def test_allowing_an_undesignated_file_adds_it_to_the_list(self):
        root = project({'a.py': '1', 'lost.py': '1'}, ['a.py'])
        designation.decide(root, 'lost.py', True, 'utile')
        self.assertEqual(designation.select(root)[0], ['a.py', 'lost.py'])

    def test_no_decision_about_a_file_outside_the_project(self):
        with self.assertRaises(describe.Refused):
            designation.decide(project({'a.py': '1'}, ['a.py']), '../a.py', True, 'x')


class Commands(unittest.TestCase):
    def test_no_list_no_agent(self):
        ran = empty() / 'ran'
        marks = agent('pathlib.Path(%r).write_text("x")\n' % str(ran))
        root = project({'a.py': '1'})
        for call in (lambda: describe.describe(root, 'x', '001-x', marks, empty()),
                     lambda: adopt.adopt(root, marks, agent('pass\n'), empty()),
                     lambda: finish.finish(root, marks, 'exit 0', empty())):
            with self.assertRaises(describe.Refused):
                call()
        self.assertFalse(ran.exists())

    def test_the_agent_sees_the_designated_files_only_and_the_report_says_the_rest(self):
        seen = empty() / 'seen'
        looks = agent('pathlib.Path(%r).write_text(repr(sorted(p.name for p in pathlib.Path("project").rglob("*") '
                      'if p.is_file())))\nprint("- E1 [inconnu] x")\n' % str(seen))
        report = describe.describe(project({'a.py': '1', 'lost.py': '1'}, ['a.py']), 'x', '001-x', looks, empty())
        self.assertEqual(seen.read_text(), repr(['a.py']))
        self.assertEqual(paths(report['cases']), ['lost.py'])
        self.assertIn('lost.py : code écarté de la copie (non désigné)', report['problems'])

    def test_the_patch_delivered_never_touches_the_list_or_the_decisions(self):
        widens = agent('pathlib.Path("project/specfactory.files").write_text("**/*")\n'
                       'pathlib.Path("project/a.py").write_text("2")\n')
        out = empty()
        finish.finish(project({'a.py': '1'}, ['a.py']), widens, 'exit 0', out)
        patch = (out / 'changes.patch').read_text(encoding='utf-8')
        self.assertIn('a.py', patch)
        self.assertNotIn(designation.LIST, patch)

    def test_a_patch_cannot_widen_the_list(self):
        for name in (designation.LIST, designation.DECISIONS):
            widens = agent('pathlib.Path("project/%s").write_text("**/*")\n' % name)
            report = finish.finish(project({'a.py': '1'}, ['a.py']), widens, 'exit 0', empty())
            self.assertIn('le correctif modifie les désignations', report['problems'])


class Evaluator(unittest.TestCase):
    def cases(self):
        return designation.select(project({'login.py': LOGIN + '\nhidden_body = 1\n'}, ['login.py']))[1]

    def test_it_receives_neither_value_nor_file_and_starts_in_an_empty_folder(self):
        seen = empty() / 'seen'
        looks = agent('pathlib.Path(%r).write_text(request + repr(os.listdir()), encoding="utf-8")\n'
                      'print("- K1 [exception] un essai")\n' % str(seen))
        case = evaluation.evaluate(self.cases(), looks, 60)[0]
        text = seen.read_text(encoding='utf-8')
        self.assertTrue(text.endswith('[]'), text[-200:])
        self.assertNotIn('abcd1234', text)
        self.assertNotIn('hidden_body', text)
        self.assertEqual((case['advice'], case['reason']), ('exception', 'un essai'))

    def test_an_unreadable_answer_is_no_advice(self):
        case = evaluation.evaluate(self.cases(), agent('print("oui, allez-y")\n'), 60)[0]
        self.assertEqual(case['advice'], 'sans avis')

    def test_advice_alone_changes_nothing(self):
        root = project({'a.py': '1', 'lost.py': '1'}, ['a.py'])
        found = evaluation.review(root, agent('print("- K1 [exception] utile")\n'), 60, answer=None)
        self.assertEqual(paths(found), ['lost.py'])
        self.assertEqual(designation.patterns(root), ['a.py'])
        self.assertFalse((root / designation.DECISIONS).exists())

    def test_the_user_answers_case_by_case(self):
        root = project({'a.py': '1', 'no.py': '1', 'yes.py': '1', 'later.py': '1'}, ['a.py'])
        answers = iter(['', 'n', 'o'])
        evaluation.review(root, None, 60, answer=lambda prompt: next(answers))
        names, cases, withheld = designation.select(root)
        self.assertEqual((names, paths(cases), withheld), (['a.py', 'yes.py'], ['later.py'], ['no.py']))

    def test_an_input_that_ends_leaves_the_cases_pending(self):
        def ended(prompt):
            raise EOFError
        root = project({'a.py': '1', 'lost.py': '1'}, ['a.py'])
        self.assertEqual(paths(evaluation.review(root, None, 60, answer=ended)), ['lost.py'])
        self.assertFalse((root / designation.DECISIONS).exists())

    def test_the_evaluator_is_told_the_type_of_the_file(self):
        seen = empty() / 'seen'
        looks = agent('pathlib.Path(%r).write_text(request, encoding="utf-8")\n' % str(seen))
        evaluation.evaluate(self.cases(), looks, 60)
        self.assertIn('K1 | login.py | source | détection', seen.read_text(encoding='utf-8'))

    def test_describe_can_ask_for_advice_too(self):
        root = project({'a.py': '1', 'lost.py': '1'}, ['a.py'])
        report = describe.describe(root, 'x', '001-x', agent('print("- E1 [inconnu] x")\n'), empty(),
                                   evaluator=agent('print("- K1 [refus] inutile")\n'))
        self.assertEqual(report['cases'][0]['advice'], 'refus')

    def test_advice_written_without_a_dash_is_read(self):
        case = evaluation.evaluate(self.cases(), agent('print("K1 [refus] un vrai secret")\n'), 60)[0]
        self.assertEqual(case['advice'], 'refus')

    def test_code_kept_among_documents_is_still_a_case_and_prose_is_not(self):
        root = project({'a.py': '1', 'docs/migration.py': '1', 'docs/notes.md': 'n', 'NOTES.md': 'n'}, ['a.py'])
        self.assertEqual(paths(designation.select(root)[1]), ['docs/migration.py'])


class Reports(unittest.TestCase):
    def test_what_the_operator_excluded_is_said_without_failing(self):
        root = project({'a.py': '1', 'src/b.py': '1'}, ['**/*'])
        report = describe.describe(root, 'x', '001-x', agent('print("- E1 [inconnu] x")\n'), empty(),
                                   exclude=['src/'])
        self.assertEqual((report['excluded'], report['problems']), (['src/b.py'], []))

    def test_a_negative_limit_of_features_is_refused(self):
        with self.assertRaises(describe.Refused):
            adopt.adopt(project({'a.py': '1'}, ['a.py']), agent('pass\n'), agent('print(1)\n'), empty(),
                        max_features=-1)

    def test_the_verification_runs_once(self):
        runs = empty() / 'runs'
        files = {'a.py': '1', 'specs/001-a/tasks.md': '- [x] T001 Ecrire a.py\n'}
        check = '"%s" -c "open(r\'%s\', \'a\').write(\'x\')"' % (sys.executable, runs)
        finish.finish(project(files, ['**/*']), agent('pass\n'), check, empty())
        self.assertEqual(runs.read_text(), 'x')


class Inventory(unittest.TestCase):
    def test_the_list_and_the_decisions_never_travel_whatever_their_case(self):
        root = project({'a.py': '1', 'SpecFactory.Files': '**/*\n', 'SPECFACTORY.decisions.json': '{}'})
        self.assertEqual([n for n in designation.select(root)[0] if n.lower() in designation.OWN], [])
        self.assertEqual(designation.propose(project({'a.py': '1', 'SpecFactory.Decisions.json': '{}'})), 1)

    def test_a_secret_file_name_is_known_in_any_case(self):
        for name in ('AUTH.JSON', '.NPMRC', 'ID_RSA', '.ENV', 'conf/.Netrc', 'Credentials.JSON'):
            self.assertEqual(inventory.kind_of(name), 'secret', name)

    def test_a_package_json_of_an_odd_shape_declares_nothing(self):
        for text in ('{"scripts": "build"}', '{"scripts": null}', '{"scripts": 3}', '{"scripts": ["test"]}',
                     '["build"]'):
            self.assertEqual(inventory.take(project({'package.json': text}))['commands'], [], text)

    def test_a_folder_without_history_needs_no_git(self):
        root = project({'a.py': '1'})
        with mock.patch.object(inventory, 'executable', return_value=None):
            report = inventory.take(root)
        self.assertEqual((paths(report['files']), report['revision']), (['a.py'], None))


if __name__ == '__main__':
    unittest.main()
