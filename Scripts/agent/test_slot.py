"""python -m unittest Scripts/agent/test_slot.py"""
import unittest
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
import slot


def forum(*lines):
    return '\n'.join('2026-12-24 1%d:00 | %s | %s | carte | 5 min | %s' % (i, *line.split('/')) for i, line in enumerate(lines))


class Turns(unittest.TestCase):
    def test_free_machine(self):
        self.assertEqual(slot.ahead(forum('a/OCCUPE/x', 'a/LIBRE/x'), 'a'), [])

    def test_held_machine(self):
        self.assertEqual(slot.ahead(forum('a/OCCUPE/x'), 'b'), ['a'])

    def test_who_finished_waits_for_the_request(self):
        lines = ['a/OCCUPE/x', 'b/DEMANDE/x', 'a/LIBRE/x']
        self.assertEqual(slot.ahead(forum(*lines), 'a'), ['b'])
        self.assertEqual(slot.ahead(forum(*lines), 'b'), [])
        lines.append('b/OCCUPE/x')
        self.assertEqual(slot.ahead(forum(*lines), 'a'), ['b'])
        lines.append('b/LIBRE/x')
        self.assertEqual(slot.ahead(forum(*lines), 'a'), [])

    def test_oldest_request_first(self):
        lines = ['c/OCCUPE/x', 'b/DEMANDE/x', 'a/DEMANDE/x', 'b/DEMANDE/encore', 'c/LIBRE/x']
        self.assertEqual(slot.ahead(forum(*lines), 'a'), ['b'])
        self.assertEqual(slot.ahead(forum(*lines), 'b'), [])

    def test_withdrawn_request(self):
        self.assertEqual(slot.ahead(forum('b/DEMANDE/x', 'b/DEMANDE/annulée, plus besoin'), 'a'), [])

    def test_request_made_during_ones_own_turn_stands(self):
        self.assertEqual(slot.read(forum('a/OCCUPE/x', 'a/DEMANDE/suite', 'a/LIBRE/x')), ([], ['a']))


if __name__ == '__main__':
    unittest.main()
