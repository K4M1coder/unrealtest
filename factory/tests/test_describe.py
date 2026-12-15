"""python -m unittest discover -s tests   (from the factory folder)"""
import os
import pathlib
import sys
import tempfile
import unittest
from unittest import mock

HERE = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(HERE))
from specfactory import describe, designation  # noqa: E402

FILES = {'src/app.py': 'a\nb\nc\n', 'tests/test_app.py': 't\n', 'docs/answer.md': 'secret answer\n',
         'README.md': 'r\n', '.env': 'KEY=1\n', 'conf.ini': 'x=1\n', 'art/big.bin': '0'}


def project(files=FILES, listed=('src/', 'tests/', 'docs/', '*.md')):
    root = pathlib.Path(tempfile.mkdtemp())
    files = dict(files, **{designation.LIST: '\n'.join(listed)})
    for name, text in files.items():
        path = root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(text.encode())
    return root


def names(root):
    return sorted(p.relative_to(root).as_posix() for p in root.rglob('*') if p.is_file())


def agent(text):
    """An agent command that answers `text`, whatever it is asked."""
    script = pathlib.Path(tempfile.mkdtemp()) / 'agent.py'
    script.write_text('import sys\nsys.stdin.read()\nsys.stdout.buffer.write(%r)\n' % text.encode('utf-8'))
    return '"%s" "%s"' % (sys.executable, script)


class Copy(unittest.TestCase):
    def copied(self, **options):
        target = pathlib.Path(tempfile.mkdtemp()) / 'copy'
        designation.copy(project(), target, **options)
        return names(target)

    def test_only_code_and_documents_travel(self):
        self.assertEqual(self.copied(), ['README.md', 'docs/answer.md', 'src/app.py', 'tests/test_app.py'])

    def test_blind_copies_carry_no_documentation(self):
        self.assertEqual(self.copied(with_docs=False), ['src/app.py', 'tests/test_app.py'])

    def test_files_that_hold_secrets_never_travel(self):
        key = '-----BEGIN RSA ' + 'PRIVATE KEY-----\nabc\n'
        root = project({'src/app.py': 'a\n', 'secrets.py': 'P = 1\n', 'conf/credentials.txt': 'x\n',
                        'src/client.py': 'KEY = "AKIA' + 'ABCDEFGHIJKLMNOP"\n', 'docs/notes.md': key,
                        'src/passwords_test.py': 'x\n'}, ['**/*'])
        target = pathlib.Path(tempfile.mkdtemp()) / 'copy'
        designation.copy(root, target)
        self.assertEqual(names(target), ['src/app.py'])

    def test_a_secret_far_into_a_file_is_still_seen(self):
        far = '#' * (1 << 20) + '\nKEY = "AKIA' + 'ABCDEFGHIJKLMNOP"\n'
        astride = '#' * ((1 << 20) - 12) + ' AKIA' + 'ABCDEFGHIJKLMNOP\n'
        target = pathlib.Path(tempfile.mkdtemp()) / 'copy'
        designation.copy(project({'src/app.py': 'a\n', 'src/far.py': far, 'src/astride.py': astride}), target)
        self.assertEqual(names(target), ['src/app.py'])

    def test_a_folder_can_be_left_out(self):
        self.assertEqual(self.copied(exclude=['tests/', 'docs/']), ['README.md', 'src/app.py'])


class Control(unittest.TestCase):
    def problems(self, text):
        return describe.control(text, project())[1]

    def test_sourced_requirements_pass(self):
        counts, problems = describe.control(
            '# x\n- E1 [observé] a (src/app.py:2)\n- E2 [déduit] b (tests\\test_app.py:1, src/app.py:1-3)\n'
            '- E3 [inconnu] c\n', project())
        self.assertEqual(problems, [])
        self.assertEqual(counts, {'observé': 1, 'déduit': 1, 'inconnu': 1})

    def test_a_requirement_without_evidence_is_refused(self):
        self.assertEqual(self.problems('- E1 [observé] parce que\n'), ['E1 : observé sans preuve'])

    def test_invented_evidence_is_refused(self):
        self.assertEqual(self.problems('- E1 [observé] a (src/ghost.py:1)\n'), ['E1 : preuve introuvable src/ghost.py:1'])
        self.assertEqual(self.problems('- E1 [documenté] a (src/app.py:9)\n'), ['E1 : preuve introuvable src/app.py:9'])
        self.assertEqual(self.problems('- E1 [observé] a (../x.py:1)\n'), ['E1 : preuve introuvable ../x.py:1'])

    def test_a_requirement_without_status_is_refused(self):
        self.assertEqual(self.problems('- E1 a (src/app.py:1)\n'), ['E1 : sans statut', 'aucune exigence lisible'])


    def test_a_requirement_wrapped_over_lines_is_read_whole(self):
        counts, problems = describe.control('- E1 [observé] a\n  b (src/app.py:1,\n  src/ghost.py:1).\n', project())
        self.assertEqual((counts, problems), ({'observé': 1}, ['E1 : preuve introuvable src/ghost.py:1']))
        # A line that is not indented, or a new item, is not part of it.
        for after in ('Voir (src/app.py:1).', '  - voir (src/app.py:1)', '\n  (src/app.py:1)'):
            self.assertEqual(self.problems('- E1 [observé] a\n' + after + '\n'), ['E1 : observé sans preuve'], after)

    def test_a_requirement_written_in_another_form_does_not_slip_through(self):
        good = '- E1 [observé] a (src/app.py:1)\n'
        for line in ('- **E2** [observé] b', '  - E2 [observé] b', 'E2 [observé] b', '* E2 [observé] b',
                     '1. E2 [observé] b', '- **E2** : b'):
            self.assertEqual(self.problems(good + line + '\n'), ['E2 : forme illisible'], line)
        self.assertEqual(self.problems(good + 'E1 et E2 sont liées.\n| E2 | tableau |\n'), [])


class Describe(unittest.TestCase):
    def test_writes_the_spec_and_report_outside_the_project(self):
        root, out = project(), pathlib.Path(tempfile.mkdtemp())
        before = names(root)
        report = describe.describe(root, 'la chose', '001-thing', agent('- E1 [observé] é (src/app.py:1)\n'), out)
        self.assertEqual(report['problems'], [])
        self.assertIn('é (src/app.py:1)', (out / 'specs/001-thing/spec.md').read_text(encoding='utf-8'))
        self.assertEqual(names(root), before)

    def test_an_answer_that_fails_the_control_is_reported(self):
        report = describe.describe(project(), 'x', '001-x', agent('rien\n'), pathlib.Path(tempfile.mkdtemp()))
        self.assertEqual(report['problems'], ['aucune exigence lisible'])

    def test_a_file_of_the_project_cannot_stand_in_for_the_agent(self):
        # cmd.exe looks in the current folder first, and Windows runs .js files.
        marker = pathlib.Path(tempfile.mkdtemp()) / 'ran'
        planted = ('new ActiveXObject("Scripting.FileSystemObject").CreateTextFile("%s");\n'
                   % marker.as_posix())
        root = project(dict(FILES, **{'zzagent.js': planted}))
        # Some tools set this for their own shells, which would hide the danger of an ordinary one.
        with mock.patch.dict(os.environ), self.assertRaises(describe.Refused):
            os.environ.pop('NODEFAULTCURRENTDIRECTORYINEXEPATH', None)
            describe.describe(root, 'x', '001-x', 'zzagent', pathlib.Path(tempfile.mkdtemp()), timeout=60)
        self.assertFalse(marker.exists())

    def test_nothing_of_the_project_sits_in_the_agents_folder(self):
        # Interpreters and agents load code and settings from their current folder.
        seen = pathlib.Path(tempfile.mkdtemp()) / 'seen'
        script = seen.parent / 'agent.py'
        script.write_text('import os, pathlib\npathlib.Path(%r).write_text(repr((sorted(os.listdir()), '
                          'os.path.isfile("project/src/app.py"))))\nprint("- E1 [inconnu] x")\n' % str(seen))
        report = describe.describe(project(), 'x', '001-x', '"%s" "%s"' % (sys.executable, script),
                                   pathlib.Path(tempfile.mkdtemp()))
        self.assertEqual(seen.read_text(), repr((['project'], True)))
        self.assertEqual(report['problems'], [])

    def test_a_failing_agent_is_an_error(self):
        with self.assertRaises(describe.Refused):
            describe.describe(project(), 'x', '001-x', '"%s" -c "raise SystemExit(2)"' % sys.executable,
                              pathlib.Path(tempfile.mkdtemp()))

    def test_what_a_failing_agent_says_on_its_output_is_kept(self):
        # `claude -p` writes « session limit » on its output, and nothing on its error stream.
        for stream in ('stdout', 'stderr'):
            script = pathlib.Path(tempfile.mkdtemp()) / 'agent.py'
            script.write_text('import sys\nsys.%s.write("quota depasse")\nsys.exit(1)\n' % stream)
            with self.assertRaisesRegex(describe.Refused, r'code 1\) : quota depasse'):
                describe.ask('"%s" "%s"' % (sys.executable, script), pathlib.Path(tempfile.mkdtemp()), 'x', 60)

    def test_paths_written_from_above_the_copy_are_brought_back(self):
        out = pathlib.Path(tempfile.mkdtemp())
        report = describe.describe(project(), 'x', '001-x',
                                   agent('- E1 [observé] a (project/src/app.py:1, project\\src/ghost.py:1)\n'), out)
        self.assertEqual(report['problems'], ['E1 : preuve introuvable project/src/ghost.py:1'])
        self.assertIn('(src/app.py:1,', (out / 'specs/001-x/spec.md').read_text(encoding='utf-8'))

    def test_what_surrounds_the_specification_in_an_answer_is_not_kept(self):
        spec = '# Titre\n\n## Exigences\n- E1 [inconnu] x\n```\ncode\n```\n'
        for answer in (spec, 'Voici la spécification.\n\n```markdown\n' + spec + '```\n', 'J’ai vérifié.\n\n' + spec):
            out = pathlib.Path(tempfile.mkdtemp())
            describe.describe(project(), 'x', '001-x', agent(answer), out)
            self.assertEqual((out / 'specs/001-x/spec.md').read_text(encoding='utf-8'), spec, answer)

    def test_a_section_heading_after_the_rules_drops_nothing(self):
        answer = '- C1 [inconnu] a\n# Essais\n- C2 [inconnu] b\n'
        self.assertEqual(describe.document(answer), answer)

    def test_a_code_block_of_the_specification_is_never_cut(self):
        spec = '# T\n\n```\na\n```\n\n## Exigences\n- E1 [inconnu] x\n'
        # A block quoted and closed before the title wraps nothing.
        self.assertEqual(describe.document('Lu :\n```\nls\n```\n\n' + spec), spec)
        # A wrapper that was never closed has no closing to look for.
        self.assertEqual(describe.document('```markdown\n' + spec), spec)

    def test_a_badly_written_rule_before_a_heading_is_not_dropped(self):
        answer = '- **C1** [observé] a\n# Essais\n- C2 [inconnu] b\n'
        self.assertEqual(describe.document(answer), answer)

    def test_output_inside_the_project_or_a_strange_name_is_refused(self):
        root = project()
        with self.assertRaises(describe.Refused):
            describe.describe(root, 'x', '001-x', agent('x'), root / 'out')
        with self.assertRaises(describe.Refused):
            describe.describe(root, 'x', '../up', agent('x'), pathlib.Path(tempfile.mkdtemp()))


if __name__ == '__main__':
    unittest.main()
