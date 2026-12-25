import unittest

import impact

KNOWN = {'sky': {'files': ['PlanetSky', 'Config/Engine'], 'feeds': ['light'], 'checks': ['a']}, 'light': {'files': ['Lamp.'], 'feeds': ['sky'], 'checks': ['b']}}


class Impact(unittest.TestCase):
    def test_a_file_belongs_by_the_start_of_its_name(self):
        self.assertEqual(impact.owners('Source/X/PlanetSky.cpp', KNOWN), ['sky'])
        self.assertEqual(impact.owners('Source/X/MyPlanetSky.cpp', KNOWN), [])

    def test_a_mark_with_a_slash_is_a_path(self):
        self.assertEqual(impact.owners('Config/Engine.ini', KNOWN), ['sky'])

    def test_what_is_touched_is_not_also_downstream(self):
        self.assertEqual(impact.reach(['sky'], KNOWN), ['light'])
        self.assertEqual(impact.reach(['sky', 'light'], KNOWN), [])

    def test_the_real_map_is_whole(self):
        known = impact.systems()
        for name, system in known.items():
            self.assertTrue(set(system['feeds']) <= set(known), name)
            for check in system['checks']:
                self.assertTrue((impact.ROOT / 'Scripts' / 'agent' / check).exists(), check)

    def test_no_source_file_is_left_out(self):
        self.assertEqual(impact.main(['--orphans']), 0)


if __name__ == '__main__':
    unittest.main()
