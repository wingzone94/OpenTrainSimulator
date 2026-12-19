"""Build the local Japanese attribution page. No remote images or requests."""
from pathlib import Path
from html import escape
import argparse,csv
root=Path(__file__).resolve().parents[2]
def render(out):
    ledger=root/'docs/asset_ledger.csv'
    with ledger.open(encoding='utf-8-sig') as f:
        rows=list(csv.DictReader(f))
    pending=sum(r['status']!='approved' for r in rows)
    page=Path(__file__).with_name('credits.html').read_text()
    out.write_text(page.replace('@@checked@@',escape(str(len(rows)))).replace('@@pending@@',str(pending)),encoding='utf8')
if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('output',type=Path)
    render(cli.parse_args().output)
