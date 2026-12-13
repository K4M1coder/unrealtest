"""python -m unittest discover -s tests   (from the factory folder)"""
import pathlib
import subprocess
import sys
import tempfile
import unittest

HERE = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(HERE))
from specfactory import flow  # noqa: E402

OK = '"%s" -c "pass"' % sys.executable
BROKEN = '"%s" -c "raise SystemExit(3)"' % sys.executable


def git(root, *args):
    return subprocess.run(['git', '-C', str(root), *args], check=True, capture_output=True, text=True).stdout.strip()


def repository():
    root = pathlib.Path(tempfile.mkdtemp()) / 'project'
    root.mkdir()
    git(root, 'init', '-q', '-b', 'main')
    for key, value in (('user.name', 'test'), ('user.email', 't@localhost'), ('commit.gpgsign', 'false'),
                       ('core.autocrlf', 'false')):
        git(root, 'config', key, value)
    commit(root, 'a.txt', 'one\n')
    return root


def commit(root, name, text):
    (root / name).write_text(text)
    git(root, 'add', name)
    git(root, 'commit', '-qm', name)


class Flow(unittest.TestCase):
    def test_each_agent_gets_its_own_branch_and_folder_outside_the_project(self):
        root = repository()
        first, second = flow.start(root, 'claude', 'T001'), flow.start(root, 'codex', 'T002')
        self.assertNotEqual(first, second)
        self.assertFalse(first.is_relative_to(root))
        self.assertEqual(git(first, 'branch', '--show-current'), 'agent/claude/T001')
        self.assertEqual(git(second, 'branch', '--show-current'), 'agent/codex/T002')
        self.assertEqual(git(root, 'branch', '--show-current'), 'main')

    def test_one_task_is_not_given_twice(self):
        root = repository()
        flow.start(root, 'claude', 'T001')
        with self.assertRaises(flow.Refused):
            flow.start(root, 'codex', 'T001')

    def test_names_cannot_lead_elsewhere(self):
        root = repository()
        for agent, task in (('../x', 'T001'), ('claude', 'a/b'), ('claude', '-f'), ('', 'T001')):
            with self.assertRaises(flow.Refused):
                flow.start(root, agent, task)

    def test_finishing_rebases_checks_merges_and_cleans_up(self):
        root = repository()
        work = flow.start(root, 'claude', 'T001')
        commit(work, 'b.txt', 'mine\n')
        commit(root, 'c.txt', 'meanwhile\n')
        flow.finish(root, 'claude', 'T001', OK)
        self.assertEqual((root / 'b.txt').read_text(), 'mine\n')
        self.assertEqual(git(root, 'rev-list', '--merges', '--count', 'main'), '0')
        self.assertFalse(work.exists())
        self.assertEqual(git(root, 'branch', '--list', 'agent/*'), '')

    def refused(self, root, work, verify=OK):
        before = git(root, 'rev-parse', 'main')
        with self.assertRaises(flow.Refused) as caught:
            flow.finish(root, 'claude', 'T001', verify)
        self.assertEqual(git(root, 'rev-parse', 'main'), before)
        self.assertTrue(work.is_dir())
        return str(caught.exception)

    def test_a_failing_check_merges_nothing(self):
        root = repository()
        work = flow.start(root, 'claude', 'T001')
        commit(work, 'b.txt', 'mine\n')
        self.assertIn('code 3', self.refused(root, work, BROKEN))
        self.assertIn('aucune vérification', self.refused(root, work, ''))

    def test_a_conflict_is_reported_and_left_clean(self):
        root = repository()
        work = flow.start(root, 'claude', 'T001')
        commit(work, 'a.txt', 'mine\n')
        commit(root, 'a.txt', 'theirs\n')
        self.assertIn('conflit', self.refused(root, work))
        self.assertEqual(git(work, 'status', '--porcelain'), '')
        self.assertEqual((work / 'a.txt').read_text(), 'mine\n')

    def test_work_not_committed_is_never_thrown_away(self):
        root = repository()
        work = flow.start(root, 'claude', 'T001')
        commit(work, 'b.txt', 'mine\n')
        (work / 'draft.txt').write_text('x')
        self.assertIn('non commité', self.refused(root, work))
        self.assertTrue((work / 'draft.txt').is_file())


if __name__ == '__main__':
    unittest.main()
