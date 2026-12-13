"""python -m unittest discover -s tests   (from the factory folder)"""
import json
import os
import pathlib
import shutil
import sys
import tempfile
import unittest
from unittest import mock

HERE = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(HERE))
from specfactory import install  # noqa: E402

KIT = {'.specify/memory/constitution.md': 'kit\n', '.claude/skills/plan/SKILL.md': 'plan\n', 'CLAUDE.md': 'kit\n'}


def fill(root, files):
    for name, text in files.items():
        path = root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(text.encode())


def staged(folder):
    """Stands for `specify init`: writes what Spec Kit would write."""
    assert not folder.exists(), 'specify init refuses an existing folder'
    fill(folder, dict(KIT, **{'.git/config': 'never copied\n'}))


def read(root):
    return {p.relative_to(root).as_posix(): p.read_text() for p in root.rglob('*') if p.is_file()}


def folder(files=None):
    root = pathlib.Path(tempfile.mkdtemp())
    fill(root, files or {})
    return root


class Install(unittest.TestCase):
    def setUp(self):
        patch = mock.patch.dict(os.environ, SPECFACTORY_STATE=tempfile.mkdtemp())
        patch.start()
        self.addCleanup(patch.stop)

    def test_adopting_adds_what_is_missing_and_overwrites_nothing(self):
        root = folder({'CLAUDE.md': 'mine\n'})
        report = install.install(root, 'adopt', staged)
        self.assertEqual(report['kept'], ['CLAUDE.md'])
        self.assertEqual(report['added'], ['.claude/skills/plan/SKILL.md', '.specify/memory/constitution.md'])
        self.assertEqual(read(root)['CLAUDE.md'], 'mine\n')
        self.assertNotIn('.git/config', read(root))

    def test_a_new_project_must_be_empty(self):
        with self.assertRaises(install.Refused):
            install.install(folder({'a.txt': 'x'}), 'new', staged)
        target = folder() / 'fresh'
        self.assertEqual(len(install.install(target, 'new', staged)['added']), 3)

    def test_adopting_needs_an_existing_project(self):
        with self.assertRaises(install.Refused):
            install.install(folder() / 'absent', 'adopt', staged)

    def test_a_file_changed_while_being_removed_is_put_back(self):
        root = folder()
        install.install(root, 'adopt', staged)
        move = pathlib.Path.rename

        def changed_just_before(path, target):
            if path.name == 'CLAUDE.md':
                path.write_text('written meanwhile\n')
            return move(path, target)

        with mock.patch.object(pathlib.Path, 'rename', changed_just_before):
            report = install.uninstall(root)
        self.assertEqual(report['kept'], ['CLAUDE.md'])
        self.assertEqual(read(root)['CLAUDE.md'], 'written meanwhile\n')
        self.assertFalse([name for name in read(root) if 'removing' in name])

    def test_another_project_put_in_the_same_folder_keeps_its_files(self):
        root = folder()
        install.install(root, 'adopt', staged)
        (root / install.MARKER).unlink()   # the folder has the same number, its content is another project
        self.assertEqual(install.uninstall(root)['removed'], [])
        self.assertEqual(read(root)['CLAUDE.md'], 'kit\n')

    def test_an_identifier_the_project_already_had_is_not_removed(self):
        root = folder({install.MARKER: 'mine-id\n'})
        install.install(root, 'adopt', staged)
        install.install(root, 'adopt', staged)
        install.uninstall(root)
        self.assertEqual(read(root)[install.MARKER], 'mine-id\n')

    def test_uninstall_removes_only_untouched_additions(self):
        root = folder({'CLAUDE.md': 'mine\n'})
        install.install(root, 'adopt', staged)
        (root / '.specify/memory/constitution.md').write_text('rewritten by the project\n')
        report = install.uninstall(root)
        self.assertEqual(report['removed'], ['.claude/skills/plan/SKILL.md'])
        self.assertEqual(report['kept'], ['.specify/memory/constitution.md'])
        # The identifier stays as long as something of ours does.
        self.assertEqual(sorted(read(root)), ['.specify/memory/constitution.md', install.MARKER, 'CLAUDE.md'])
        self.assertFalse((root / '.claude').exists())

    def test_installing_twice_keeps_the_record_of_the_first(self):
        root = folder()
        install.install(root, 'adopt', staged)
        install.install(root, 'adopt', staged)
        self.assertEqual(len(install.uninstall(root)['removed']), 3)
        self.assertEqual(read(root), {})

    def test_a_record_shipped_by_the_project_deletes_nothing(self):
        outside = folder({'victim.txt': 'keep me\n'})
        root = folder({'README.md': 'mine\n'})
        fill(root, {'.specify/specfactory.json': json.dumps(
            {'files': {'README.md': install.digest(root / 'README.md'),
                       str(outside / 'victim.txt'): install.digest(outside / 'victim.txt')}})})
        self.assertEqual(install.uninstall(root)['removed'], [])
        self.assertEqual(sorted(read(root)), ['.specify/specfactory.json', 'README.md'])
        self.assertTrue((outside / 'victim.txt').exists())

    def test_another_project_at_the_same_path_loses_nothing(self):
        root = pathlib.Path(tempfile.mkdtemp()) / 'p'
        install.install(root, 'new', staged)
        shutil.rmtree(root)
        fill(root, KIT)
        self.assertEqual(install.uninstall(root)['removed'], [])
        self.assertEqual(read(root), KIT)

    def test_nothing_of_the_project_is_rewritten_by_installing(self):
        root = folder({'.specify/specfactory.json': 'theirs\n'})
        install.install(root, 'adopt', staged)
        self.assertEqual(read(root)['.specify/specfactory.json'], 'theirs\n')

    def test_a_failure_midway_leaves_no_file_unrecorded(self):
        root, copy, calls = folder(), shutil.copyfileobj, []

        def fails_at_the_second_file(read_from, write_to):
            calls.append(1)
            if len(calls) == 2:
                raise OSError('disk full')
            copy(read_from, write_to)

        with mock.patch.object(shutil, 'copyfileobj', fails_at_the_second_file), self.assertRaises(OSError):
            install.install(root, 'adopt', staged)
        left = sorted(set(read(root)) - {install.MARKER})
        # Installing again does not pass over the half written file in silence.
        self.assertIn('.specify/memory/constitution.md', install.install(root, 'adopt', staged)['kept'])
        (root / 'CLAUDE.md').unlink()
        report = install.uninstall(root)
        # Whole files go; the half written one is said to stay.
        self.assertEqual(sorted(report['removed'] + report['kept']), left)
        self.assertEqual(len(report['removed']), 1)

    def test_nothing_is_added_when_it_cannot_be_recorded(self):
        root, blocker = folder(), folder({'file': 'x'}) / 'file'
        with mock.patch.dict(os.environ, SPECFACTORY_STATE=str(blocker)), self.assertRaises(OSError):
            install.install(root, 'adopt', staged)
        self.assertEqual(read(root), {})

    def test_a_record_inside_the_project_is_refused(self):
        root = folder({'README.md': 'mine\n'})
        with mock.patch.dict(os.environ, SPECFACTORY_STATE=str(root / 'state')):
            for call in (lambda: install.install(root, 'adopt', staged), lambda: install.uninstall(root)):
                with self.assertRaisesRegex(install.Refused, 'dans le projet'):
                    call()
        self.assertEqual(read(root), {'README.md': 'mine\n'})

    def test_uninstall_leaves_the_folders_it_did_not_make(self):
        root = folder()
        (root / '.claude').mkdir()
        (root / '.specify/memory').mkdir(parents=True)
        install.install(root, 'adopt', staged)
        install.install(root, 'adopt', staged)
        install.uninstall(root)
        self.assertEqual(sorted(p.relative_to(root).as_posix() for p in root.rglob('*')),
                         ['.claude', '.specify', '.specify/memory'])

    @unittest.skipUnless(os.name == 'nt', 'junctions are a Windows thing; symlinks need rights there')
    def test_nothing_is_written_through_a_junction(self):
        import _winapi
        outside, root = folder(), folder()
        _winapi.CreateJunction(str(outside), str(root / '.claude'))
        report = install.install(root, 'adopt', staged)
        self.assertIn('.claude/skills/plan/SKILL.md', report['kept'])
        self.assertEqual(read(outside), {})

    def test_a_file_where_a_folder_is_needed_is_left_alone(self):
        root = folder({'.claude': 'a file\n'})
        report = install.install(root, 'adopt', staged)
        self.assertIn('.claude/skills/plan/SKILL.md', report['kept'])
        self.assertEqual(read(root)['.claude'], 'a file\n')


if __name__ == '__main__':
    unittest.main()
