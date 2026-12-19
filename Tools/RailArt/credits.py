"""Self-contained, offline attribution page for the locally installed station art."""
import argparse
import base64
import html
import re
from pathlib import Path
from station_art import sources, check_file
from urllib.parse import unquote
from transfer_art import records as transfer_sources, verified

def card(item, cache):
    source=cache/(item['id']+Path(item['url']).suffix)
    check_file(source,item)
    uri=base64.b64encode(source.read_bytes()).decode('ascii')
    name=html.escape(item['name'])
    maker=html.escape(item['author'])
    tag=item['id']
    title=html.escape(unquote(item['file'].split('File:',1)[1]).replace('_',' '))
    original=html.escape(item['file'])
    prefix=re.match(r'[A-Z]+',tag)[0]
    mime='svg+xml' if source.suffix=='.svg' else 'png'
    height=round(62*int(item['h'])/int(item['w']))
    credit=item['credit']
    public=item['licence']=='Public domain'
    terms=('<a class="license" href="'+original+'">パブリックドメイン（原典参照） ↗</a>' if public else
           '<a class="license" rel="license" href="'+html.escape(item['licence'])+'">CC BY-SA 4.0 ↗</a>')
    where=('<a href="'+html.escape(credit)+'">出典資料 ↗</a>' if credit.startswith('https://')
           else '作者による自作' if credit=='Own work' else html.escape(credit))
    return f'''<article id="{tag}" data-line="{prefix}" data-key="{tag} {name} {maker}" data-transfer="{int('transfer' in item)}">
    <div class="art"><img width="62" height="{height}" alt="{tag} {name}" src="data:image/{mime};base64,{uri}"></div>
    <div class="info"><div class="id">{tag}</div><h3>{name}</h3><p>作者　{maker}</p><p>{where}</p>
    <p><a href="{original}">{title} ↗</a></p>
    <p>{terms}
    <time datetime="{item['ts']}">{item['ts'][:10]}</time></p></div></article>'''

def render(records, cache, destination):
    if not records:
        raise ValueError('no station artwork included')
    rows=''.join(card(r,cache) for r in records)
    css=Path(__file__).with_name('credits.html').read_text()
    result=css.replace('<!-- CARDS -->',rows).replace('<!-- COUNT -->',str(len(records)))
    if result.count('data:image/')!=len(records) or not all(
        len(re.findall(f'id="{r["id"]}"',result))==1 for r in records):
        raise ValueError('incomplete list')
    destination.parent.mkdir(parents=True,exist_ok=True)
    destination.write_text(result,encoding='utf8')
    print(destination,len(records),destination.stat().st_size)

if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('cache',type=Path)
    p.add_argument('output',type=Path)
    args=p.parse_args()
    project=Path(__file__).resolve().parents[2]
    atlas=project/'Data/Transit/transfer.oticons'
    collection=sources()
    if atlas.exists():
        data=atlas.read_bytes()
        available={r['id']:r for r in verified(args.cache,transfer_sources())}
        if len(data)!=520+512*512*4 or data[:8]!=b'OTTR0001':raise ValueError('wrong transfer atlas')
        for slot in range(8,520,8):
            code=data[slot:slot+8].rstrip(b'\0').decode()
            if code:collection.append(dict(available[code],transfer=True))
    render(collection,args.cache,args.output)
