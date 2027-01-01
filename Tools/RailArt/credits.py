"""Build the local Japanese attribution page. No remote images or requests."""
import argparse
from collections import Counter
import csv
from hashlib import sha256
from io import StringIO
from pathlib import Path

root = Path(__file__).resolve().parents[2]


def render_page():
    ledger = (root / 'docs/asset_ledger.csv').read_bytes()
    # Count the same bytes that identify the reviewed ledger, including its BOM/CRLF.
    rows = csv.DictReader(StringIO(ledger.decode('utf-8-sig'), newline=''))
    counts = Counter()
    for row in rows:
        status = row['status']
        if status not in ('pending', 'approved'):
            raise ValueError(f'Unclassified ledger status on line {rows.line_num}: {status!r}')
        counts[status] += 1
        if status == 'approved' and row['redistribution_scope'] == '個人利用限定・非公開':
            counts['private'] += 1
    total = counts['approved'] + counts['pending']
    if not total:
        raise ValueError('Empty asset ledger')
    page = Path(__file__).with_name('credits.html').read_text(encoding='utf-8')
    for key, value in (('total', total), ('pending', counts['pending']),
                       ('approved', counts['approved']), ('private', counts['private']),
                       ('sha256', sha256(ledger).hexdigest())):
        page = page.replace(f'@@{key}@@', str(value))
    return page


def render(out):
    out.write_text(render_page(), encoding='utf-8')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('output', type=Path)
    render(cli.parse_args().output)
