"""python Scripts/agent/test_tasks.py"""
import pathlib
import subprocess
import sys
import tempfile
import unittest

import tasks


def git(root, *args):
    return subprocess.run(['git', '-C', str(root), '-c', 'user.name=t', '-c', 'user.email=t@t', '-c',
                           'commit.gpgsign=false', *args], check=True, capture_output=True, text=True).stdout.strip()


class ProofRevision(unittest.TestCase):
    def setUp(self):
        self.root = pathlib.Path(tempfile.mkdtemp())
        git(self.root, 'init', '-q')
        (self.root / 'Source').mkdir()
        (self.root / 'Source/a.cpp').write_text('1')
        (self.root / 'notes.md').write_text('1')
        git(self.root, 'add', '.')
        git(self.root, 'commit', '-qm', 'one')
        self.rev = git(self.root, 'rev-parse', 'HEAD')

    def test_commit_check_exit_codes(self):
        script = self.root / 'Scripts/agent/tasks.py'
        script.parent.mkdir(parents=True)
        script.write_bytes(pathlib.Path(tasks.__file__).read_bytes())
        data = self.root / 'docs/tracking.json'
        data.parent.mkdir()
        data.write_text('{}')

        def check(revisions):
            return subprocess.run([sys.executable, str(script), 'commits', revisions],
                                  capture_output=True).returncode

        git(self.root, 'commit', '--allow-empty', '-qm', 'fix: regression (T226)')
        self.assertEqual(check('HEAD~1..HEAD'), 0)
        git(self.root, 'commit', '--allow-empty', '-qm', 'fix: regression')
        self.assertEqual(check('HEAD~1..HEAD'), 1)
        self.assertEqual(check('missing..HEAD'), 1)

    def test_untouched_code_keeps_the_proof(self):
        (self.root / 'notes.md').write_text('2')
        self.assertEqual(tasks.changed_since(self.rev, self.root), [])

    def test_modified_code_voids_the_proof(self):
        (self.root / 'Source/a.cpp').write_text('2')
        self.assertEqual(tasks.changed_since(self.rev, self.root), ['Source/a.cpp'])

    def test_a_new_file_voids_the_proof(self):
        (self.root / 'Source/b.cpp').write_text('1')
        self.assertEqual(tasks.changed_since(self.rev, self.root), ['Source/b.cpp'])

    def test_a_later_commit_voids_the_proof(self):
        (self.root / 'Source/a.cpp').write_text('2')
        git(self.root, 'commit', '-qam', 'two')
        self.assertEqual(tasks.changed_since(self.rev, self.root), ['Source/a.cpp'])

    def test_the_factory_is_code_too(self):
        (self.root / 'factory').mkdir()
        (self.root / 'factory/a.py').write_text('1')
        self.assertEqual(tasks.changed_since(self.rev, self.root), ['factory/a.py'])

    def test_an_unknown_revision_is_refused(self):
        self.assertIsNone(tasks.resolve('0' * 40, self.root))
        self.assertEqual(tasks.resolve(self.rev[:8], self.root), self.rev)


class DemandLedger(unittest.TestCase):
    CAHIER = '| R1 | a | b |\n| R2 | c | d |\n'

    def problems(self, *rows):
        return tasks.demand_problems('\n'.join(rows), self.CAHIER, {'T001'}, {'C1'})

    def test_a_traced_ledger_passes(self):
        self.assertEqual(self.problems('| D1 | 0 | ajout | x | R1 | T001 |',
                                       '| D2 | 1 | correction | y | R2 | C1 |',
                                       '| D3 | 2 | question | z | | AGENTS.md |'), [])

    def test_a_demand_without_follow_up_is_reported(self):
        self.assertEqual(self.problems('| D1 | 0 | ajout | x | R1, R2 | plus tard |'),
                         ['D1 : ajout sans exigence ou sans tâche ni critère'])

    def test_unknown_references_are_reported(self):
        self.assertEqual(self.problems('| D1 | 0 | ajout | x | R1, R2, R9 | T001, T999, G7 |'),
                         ['D1 : référence inconnue R9', 'D1 : référence inconnue G7', 'D1 : référence inconnue T999'])

    def test_a_requirement_without_demand_is_reported(self):
        self.assertEqual(self.problems('| D1 | 0 | ajout | x | R1 | T001 |'), ['R2 : aucune demande ne la cite'])

    def test_a_skipped_message_is_reported(self):
        self.assertEqual(self.problems('| D1 | 0 | ajout | x | R1, R2 | T001 |', '| D2 | 2 | ajout | y | R1 | T001 |'),
                         ['message 1 : absent du registre'])


class CommitLinks(unittest.TestCase):
    def test_code_commits_must_name_their_task(self):
        subjects = ['feat(x): a (T001)', 'fix: b', 'docs: c', 'test(y): d (T012, T013)', 'refactor: e']
        self.assertEqual(tasks.unlinked(subjects), ['fix: b', 'refactor: e'])

    def test_code_commits_must_carry_their_documentation(self):
        commits = [('feat: a (T001)', ['Source/a.cpp', 'docs/PROGRESS.md']), ('fix: b (T001)', ['Source/b.cpp']),
                   ('chore: c', ['Content/x.uasset']), ('docs: d', ['docs/a.md']), ('feat: e (T001)', ['Scripts/e.py', 'CHANGELOG.md'])]
        self.assertEqual(tasks.undocumented(commits), ['fix: b (T001)', 'chore: c'])


class IndependentReview(unittest.TestCase):
    TASK = {'id': 'T001', 'agent': 'claude', 'review_required': True}

    def missing(self, reviews, rev='abc'):
        return tasks.review_missing(dict(self.TASK, reviews=reviews), rev, unchanged=lambda a, b: a == b)

    def test_an_ordinary_task_needs_none(self):
        self.assertIsNone(tasks.review_missing({'id': 'T002', 'agent': 'claude'}, 'abc'))

    def test_the_author_cannot_review_their_own_work(self):
        self.assertIn('autre agent', self.missing([{'agent': 'Claude', 'rev': 'abc', 'verdict': 'accepte'}]))

    def test_a_review_of_an_older_code_does_not_count(self):
        self.assertIn('révision', self.missing([{'agent': 'codex', 'rev': 'old', 'verdict': 'accepte'}]))

    def test_a_refusal_keeps_the_task_open(self):
        self.assertIn('refus', self.missing([{'agent': 'codex', 'rev': 'abc', 'verdict': 'refuse'}]))

    def test_the_latest_review_of_another_agent_decides(self):
        self.assertIsNone(self.missing([{'agent': 'codex', 'rev': 'abc', 'verdict': 'refuse'},
                                        {'agent': 'codex', 'rev': 'abc', 'verdict': 'accepte'}]))


if __name__ == '__main__':
    unittest.main()
