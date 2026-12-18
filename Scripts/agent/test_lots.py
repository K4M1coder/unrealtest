import unittest

import lots


CRITERIA = [{"id": "A1", "score": 1}, {"id": "A2", "score": 2}, {"id": "B1", "score": 0}, {"id": "F1", "score": 0}]


class Lots(unittest.TestCase):
    def test_a_lot_lists_the_criteria_below_their_target(self):
        lot = {"id": "L1", "targets": {"A1": 2, "A2": 1, "B1": 1}}
        self.assertEqual(lots.missing(lot, CRITERIA), [("A1", 1, 2), ("B1", 0, 1)])

    def test_a_lot_for_whole_areas_skips_the_other_areas(self):
        lot = {"id": "L4", "all": 2, "areas": ["A", "B"]}
        self.assertEqual(lots.missing(lot, CRITERIA), [("A1", 1, 2), ("B1", 0, 2)])

    def test_the_current_lot_is_the_first_one_not_reached(self):
        plan = [{"id": "L0", "targets": {"A2": 2}}, {"id": "L1", "targets": {"A1": 2}}, {"id": "L2", "targets": {"B1": 1}}]
        self.assertEqual(lots.current(plan, CRITERIA)["id"], "L1")

    def test_every_lot_reached_means_no_current_lot(self):
        self.assertIsNone(lots.current([{"id": "L0", "targets": {"A2": 2}}], CRITERIA))

    def test_a_target_on_an_unknown_criterion_is_an_error(self):
        with self.assertRaises(KeyError):
            lots.missing({"id": "L0", "targets": {"Z9": 1}}, CRITERIA)


if __name__ == "__main__":
    unittest.main()
