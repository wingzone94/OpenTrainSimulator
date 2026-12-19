from pathlib import Path
import re
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]/'Tools/Routes'))
from timetable import render


class PrintedSchedule(unittest.TestCase):
    def test_services(self):
        for tokyo,start,count,dest,first in [(False,'久里浜',9,'大船',1),(True,'逗子',14,'東京',6)]:
            with self.subTest(destination=dest):
                html=render(tokyo)
                self.assertNotIn('架空',html)
                self.assertIn(f'{start} 発　{dest} 行',html)
                rows=re.findall(r'<tr><th scope="row"><i>JO(\d+)</i>(.*?)</th>',html)
                self.assertEqual([int(n) for n,_ in rows],list(range(first,first+count)))
                self.assertEqual((rows[0][1],rows[-1][1]),(start,dest))
                times=list(map(int,re.findall(r'data-t="(\d+)"',html)))
                self.assertEqual(len(times),2*(count-1))
                self.assertEqual(times,sorted(times))
                self.assertEqual(times[0],0)
                self.assertEqual(html.count('data-h="'),4)
                if tokyo:
                    self.assertEqual(times[-1],3525)
                    self.assertIn('12:58:45',html)
