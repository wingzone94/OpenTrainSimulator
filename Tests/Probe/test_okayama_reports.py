"""Fixtures test the report verifier only. They are not UE captures."""
import unittest
from verify_drives import verify_okayama


class OkayamaReports(unittest.TestCase):
    def test_title(self):
        names = ['02_selection', '03_ready', '09_cm', '10_joined',
                 '11_other', '12_pause', '13_back']
        events = [dict(event='link', shot=name) for name in names]
        events[1].update(view=1, gap=8)
        events[2].update(gap=.04)
        events[3].update(stock=38, waiting=38, pair=15, cars=14, score=96, gap=0, view=0)
        events[4].update(view=1)
        events[5].update(gap=8)
        events[6].update(cars=0)
        verify_okayama(events, set(names), True)
        for missing in names:
            with self.assertRaises(ValueError):
                verify_okayama(events, set(names)-{missing}, True)
        for change in [dict(cars=7), dict(pair=9), dict(score=0), dict(gap=1)]:
            bad = list(events)
            bad[3] = dict(events[3], **change)
            with self.assertRaises(ValueError):
                verify_okayama(bad, set(names), True)

    def test_departure(self):
        names = ['10_okayama_preview', '11_task_ready', '12_task_side',
                 '13_task_result', '14_task_return']
        events = [dict(event='chooser', screen=name, selection=129) for name in names]
        events.insert(4, dict(event='branch_link', site=6, from_menu=1,
                              station_m=88600, cars=14, score=96))
        verify_okayama(events, set(names), False)
        for index, key in [(0, 'selection'), (4, 'station_m'), (5, 'selection')]:
            bad = list(events)
            bad[index] = dict(events[index], **{key: 0})
            with self.assertRaises(ValueError):
                verify_okayama(bad, set(names), False)


if __name__ == '__main__':
    unittest.main()
