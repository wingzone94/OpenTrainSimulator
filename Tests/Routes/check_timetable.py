"""Check source coverage separately from the fictional operations regression suite."""
import argparse
import csv
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
NETWORK = ROOT / 'Data/Routes/yokosuka_sobu_network.json'
LEDGER = ROOT / 'docs/timetable_sources.csv'
FIELDS = ('serviceId destination status publication publisher issue effectiveDate pageColumn '
          'locator accessed trainNumber category operatingDays actualStart actualEnd '
          'stopsAndTimes coupling verifiedScope gameChanges reviewedBy').split()


def inspect(network, rows, strict):
    errors = []
    known = {s['id']: s['calls'][-1]['nodeId'] for s in network['services']}
    required = {s['id'] for s in network['services'] if 'legacy' in s['era'] or 'legacy' in s['serviceClass']}
    seen = set()
    for row in rows:
        sid = row['serviceId']
        if sid in seen or sid not in known or known.get(sid) != row['destination']:
            errors.append(f'{sid}: duplicate or invalid service/destination')
        seen.add(sid)
        missing = [k for k in FIELDS if not (row.get(k) or '').strip()]
        if row['status'] == 'verified':
            if missing:
                errors.append(f'{sid}: incomplete evidence: {missing}')
        elif row['status'] != 'pending' or strict:
            errors.append(f'{sid}: not verified from a historical timetable')
    for sid in sorted(required - seen):
        errors.append(f'{sid}: missing source row')
    return errors


if __name__ == '__main__':
    cli = argparse.ArgumentParser()
    cli.add_argument('--m8', action='store_true', help='reject every unverified timetable')
    args = cli.parse_args()
    with LEDGER.open(encoding='utf-8', newline='') as stream:
        reader = csv.DictReader(stream)
        if reader.fieldnames != FIELDS:
            raise SystemExit('Invalid source ledger columns')
        entries = list(reader)
    problems = inspect(json.loads(NETWORK.read_text(encoding='utf-8')), entries, args.m8)
    print('Rows:', len(entries), 'pending:', sum(x['status']=='pending' for x in entries))
    for error in problems:
        print(error)
    raise SystemExit(int(bool(problems)))
