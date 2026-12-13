"""python Scripts/agent/test_tasks.py"""
import pathlib
import subprocess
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

    def test_an_unknown_revision_is_refused(self):
        self.assertIsNone(tasks.resolve('0' * 40, self.root))
        self.assertEqual(tasks.resolve(self.rev[:8], self.root), self.rev)


if __name__ == '__main__':
    unittest.main()
