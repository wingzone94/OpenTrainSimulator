"""Synthetic checks only. No real historical claim is made by this fixture."""
import unittest
from check_timetable import FIELDS, inspect


class SourceChecks(unittest.TestCase):
    def setUp(self):
        self.network = {'services': [dict(id='test', calls=[dict(nodeId='test_station')],
                                           era='fictional_legacy_through', serviceClass='rapid')]}
        self.row = {key: 'synthetic' for key in FIELDS}
        self.row.update(serviceId='test', destination='test_station', status='verified')

    def test_complete_record(self):
        self.assertEqual(inspect(self.network, [self.row], True), [])

    def test_unverified_blocked_at_m8(self):
        self.row.update(status='pending', pageColumn='')
        self.assertEqual(inspect(self.network, [self.row], False), [])
        self.assertTrue(inspect(self.network, [self.row], True))

    def test_missing_page(self):
        self.row.update(pageColumn=' ')
        self.assertTrue(inspect(self.network, [self.row], True))

    def test_missing_or_mismatched_service(self):
        self.assertTrue(inspect(self.network, [], True))
        self.assertTrue(inspect(self.network, [dict(self.row, destination='other')], True))

    def test_duplicates(self):
        self.assertTrue(inspect(self.network, [self.row, self.row], True))


if __name__ == '__main__':
    unittest.main()
