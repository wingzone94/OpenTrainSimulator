"""Compare the authored Japanese line to every mora actually sent to VOICEVOX.
No audio device, Internet connection or voice model required. This check does
not certify accent, audibility, full real-world readings or speaker resemblance.
"""
import argparse
import csv
import json
import re
from pathlib import Path

LEX = (
    ('お降りの方は','オオリノカタワ'), ('お支度','オシタク'), ('お乗り換え','オノリカエ'),
    ('お忘れ物','オワスレモノ'), ('ご注意','ゴチュウイ'), ('ちかてつ','チカテツ'),
    ('次は','ツギワ'), ('まもなく','マモナク'), ('終点','シュウテン'),
    ('に着きます','ニツキマス'), ('止まります','トマリマス'), ('ください','クダサイ'),
    ('は','ワ'), ('に','ニ'), ('です','デス'), ('。',''), ('、',''))
VOWELS = {ch:v for v,letters in zip('アイウエオ',
    ('アカガサザタダナハバパマヤャラワァ', 'イキギシジチニヒビピミリィ',
     'ウクグスズツヌフブプムユュルヴゥ', 'エケゲセゼテデネヘベペメレェ',
     'オコゴソゾトドノホボポモヨョロヲォ')) for ch in letters}

def normalize(s):
    # Japanese modern station pronunciations use the same sound for ず and づ.
    # In this dictionary, e.g. ジョウ and ジョオ are the same long vowel.
    kana=''
    for c in s.replace('ヅ','ズ').replace('ヂ','ジ'):
        before=VOWELS.get(kana[-1:],'')
        if c=='ー':
            assert before,s
            c=before
        elif c=='ウ' and before=='オ':
            c='オ'
        kana+=c
    assert re.fullmatch('[ァ-ヴ]+',kana),kana
    return kana

def expected(line):
    for word,spoken in LEX:
        line=line.replace(word,spoken)
    return normalize(line)

def query_moras(q):
    return ''.join(m['text'] for p in q['accent_phrases'] for m in p['moras'])

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('plan',type=Path)
    parser.add_argument('--legacy',type=Path,nargs='+',default=[])
    parser.add_argument('--report',type=Path,required=True)
    args=parser.parse_args()
    def read(p):return json.loads(p.read_text(encoding='utf-8-sig'))
    plan=read(args.plan/'plan.json')
    records={}
    for file in args.legacy:
        for row in read(file)['records']:
            records[Path(row['file']).stem]=row
    rows=[]
    bad=[]
    for name,details in sorted(plan.items()):
        note=records[name] if name in records else read(args.plan/(name+'.json'))
        original=details['text']
        actual=query_moras(note['query'])
        ok=normalize(actual)==expected(original)
        if not ok:bad.append((name,original,actual))
        rows.append([name,details['ja'],original,expected(original),actual,'PASS' if ok else 'FAIL',note['sha256']])
    with args.report.open('w',newline='',encoding='utf-8-sig') as f:
        writer=csv.writer(f)
        writer.writerow(['ファイル','駅名','原稿','想定する読み・長音等を統一','音声合成に渡したモーラ','読み照合','原本WAV SHA-256'])
        writer.writerows(rows)
    print(len(rows),'entries,',len(bad),'differences (mora text only)')
    for example in bad[:6]:print(*example)
    return 1 if bad or not rows else 0

if __name__=='__main__':raise SystemExit(main())
