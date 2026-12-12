"""python Scripts/agent/test_coord.py"""
import os
import tempfile
import unittest

os.environ['AGENT_COORD_DIR'] = tempfile.mkdtemp()
import coord


class Coordination(unittest.TestCase):
    def setUp(self):
        for name in os.listdir(coord.folder()):
            os.remove(os.path.join(coord.folder(), name))

    def test_a_resource_has_one_holder(self):
        self.assertTrue(coord.claim('editor', 'a', now=0))
        self.assertFalse(coord.claim('editor', 'b', now=10))
        self.assertTrue(coord.claim('editor', 'a', now=10), 'the holder may renew')

    def test_release_is_for_the_holder_only(self):
        coord.claim('editor', 'a', now=0)
        self.assertFalse(coord.release('editor', 'b'))
        self.assertTrue(coord.release('editor', 'a'))
        self.assertTrue(coord.claim('editor', 'b', now=1))

    def test_a_dead_agent_loses_its_claims(self):
        coord.claim('task:T076', 'a', now=0, ttl=30)
        self.assertFalse(coord.claim('task:T076', 'b', now=29 * 60))
        self.assertTrue(coord.claim('task:T076', 'b', now=31 * 60))

    def test_heartbeat_keeps_every_claim_alive(self):
        coord.claim('editor', 'a', now=0, ttl=30)
        coord.claim('task:T076', 'a', now=0, ttl=30)
        coord.heartbeat('a', now=20 * 60)
        self.assertFalse(coord.claim('editor', 'b', now=45 * 60))
        self.assertFalse(coord.claim('task:T076', 'b', now=45 * 60))

    def test_the_successor_reads_what_was_noted(self):
        coord.claim('task:T076', 'a', now=0)
        coord.note('T076', 'a', 'semis fait, matériau à brancher', now=5)
        self.assertIn('matériau à brancher', coord.notes('T076'))

    def test_a_taken_over_claim_is_recorded(self):
        coord.claim('task:T076', 'a', now=0)
        coord.claim('task:T076', 'b', now=3600)
        self.assertIn('repris', coord.notes('T076'))

    def test_guard_blocks_only_someone_else(self):
        self.assertIsNone(coord.blocker('editor', 'b', now=0))
        coord.claim('editor', 'a', now=0)
        self.assertEqual(coord.blocker('editor', 'b', now=1), 'a')
        self.assertIsNone(coord.blocker('editor', 'a', now=1))

    def test_resource_names_cannot_escape_the_folder(self):
        coord.claim('asset:/Game/../../x', 'a', now=0)
        self.assertEqual(len(os.listdir(coord.folder())), 1)


if __name__ == '__main__':
    unittest.main()
