"""python -m unittest discover -s tests   (from the factory folder)"""
import datetime
import pathlib
import sys
import tempfile
import unittest

HERE = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(HERE))
from specfactory import release  # noqa: E402

DAY = datetime.date(2026, 1, 2)
LOG = '''# Changelog

## [Unreleased]

### Fixed
- a crash

## [1.2.3] - 2026-01-01

### Added
- first
'''


def project(log=LOG, version='1.2.3\n'):
    root = pathlib.Path(tempfile.mkdtemp())
    if log is not None:
        (root / 'CHANGELOG.md').write_text(log, encoding='utf-8')
    if version is not None:
        (root / 'VERSION').write_text(version, encoding='utf-8')
    return root


class Release(unittest.TestCase):
    def test_a_sound_changelog_passes(self):
        self.assertEqual(release.check(project()), [])

    def test_what_is_wrong_is_named(self):
        for log, version, expected in (
                (None, '1.2.3', 'CHANGELOG.md absent'),
                (LOG.replace('## [Unreleased]', '## Next'), '1.2.3', 'section « Unreleased » absente'),
                (LOG.replace('[1.2.3]', '[1.2]'), '1.2.3', 'version non sémantique : 1.2'),
                (LOG.replace('2026-01-01', 'hier'), '1.2.3', 'date absente ou fausse : 1.2.3'),
                (LOG.replace('### Added', '### Stuff'), '1.2.3', 'rubrique inconnue : Stuff'),
                (LOG + '\n## [2.0.0] - 2025-01-01\n', '1.2.3', 'versions dans le désordre : 2.0.0'),
                (LOG, '9.9.9', 'VERSION (9.9.9) ne correspond pas au changelog (1.2.3)')):
            self.assertIn(expected, release.check(project(log, version)), expected)

    def test_a_title_that_cannot_be_read_is_not_passed_over(self):
        # Passed over, its entries joined the unreleased ones and the next number forgot this version.
        log = LOG.replace('[1.2.3] - ', '[1.2.3] ')
        self.assertIn('titre de section illisible : ## [1.2.3] 2026-01-01', release.check(project(log)))
        with self.assertRaises(release.Refused):
            release.release(project(log), DAY)

    def test_an_indented_title_is_not_passed_over(self):
        # Markdown reads up to three spaces before « ## » as the same title.
        log = LOG.replace('## [1.2.3]', '   ## [1.2.3]')
        self.assertIn('titre de section illisible : ## [1.2.3] - 2026-01-01', release.check(project(log)))

    def test_a_withdrawn_version_is_still_a_version(self):
        root = project(LOG.replace('2026-01-01', '2026-01-01 [YANKED]'))
        self.assertEqual(release.check(root), [])
        self.assertEqual(release.release(root, DAY), '1.2.4')

    def test_two_unreleased_sections_are_refused(self):
        root = project(LOG.replace('## [1.2.3]', '## [Non publié]\n\n## [1.2.3]'))
        self.assertIn('plusieurs sections non publiées', release.check(root))
        with self.assertRaises(release.Refused):
            release.release(root, DAY)

    def test_the_first_release_follows_the_version_the_project_has(self):
        first = LOG.split('## [1.2.3]')[0]
        root = project(first, '3.4.0\n')
        self.assertEqual(release.release(root, DAY), '3.4.1')
        root = project(first, 'v3\n')
        self.assertIn('VERSION non sémantique : v3', release.check(root))
        with self.assertRaises(release.Refused):
            release.release(root, DAY)
        self.assertEqual((root / 'VERSION').read_text(), 'v3\n')

    def test_the_level_follows_what_changed(self):
        for heading, expected in (('Fixed', '1.2.4'), ('Security', '1.2.4'), ('Added', '1.3.0'),
                                  ('Changed', '1.3.0'), ('Removed', '2.0.0'), ('Supprimé', '2.0.0'),
                                  ('Corrigé', '1.2.4')):
            root = project(LOG.replace('### Fixed', '### ' + heading))
            self.assertEqual(release.release(root, DAY), expected, heading)

    def test_before_1_0_a_removal_raises_the_minor_number(self):
        root = project(LOG.replace('1.2.3', '0.4.1').replace('### Fixed', '### Removed'), '0.4.1\n')
        self.assertEqual(release.release(root, DAY), '0.5.0')

    def test_releasing_dates_the_section_and_opens_a_new_one(self):
        root = project()
        release.release(root, DAY)
        self.assertEqual((root / 'VERSION').read_text(), '1.2.4\n')
        self.assertIn('## [Unreleased]\n\n## [1.2.4] - 2026-01-02\n\n### Fixed\n- a crash\n\n## [1.2.3]',
                      (root / 'CHANGELOG.md').read_text(encoding='utf-8'))
        self.assertEqual(release.check(root), [])

    def test_nothing_to_release_changes_nothing(self):
        root = project(LOG.replace('### Fixed\n- a crash\n', ''))
        with self.assertRaises(release.Refused):
            release.release(root, DAY)
        self.assertEqual((root / 'VERSION').read_text(), '1.2.3\n')

    def test_starting_never_replaces_a_changelog(self):
        root = project(None, None)
        release.start(root)
        self.assertEqual(release.check(root), [])
        with self.assertRaises(release.Refused):
            release.start(root)


if __name__ == '__main__':
    unittest.main()
