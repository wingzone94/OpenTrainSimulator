"""Self-contained, offline attribution page for the locally installed station art."""
import argparse
import base64
import html
import re
from pathlib import Path
from station_art import sources, check_file

def card(item, cache):
    source=cache/(item['id']+'.png')
    check_file(source,item)
    uri=base64.b64encode(source.read_bytes()).decode('ascii')
    name=html.escape(item['name'])
    maker=html.escape(item['author'])
    tag=item['id']
    title='JR '+tag[:2]+'-'+tag[2:]+' station number.png'
    original=html.escape(item['file'])
    where=('<a href="'+html.escape(item['credit'])+'">JR東日本の資料</a>'
           if item['credit'].startswith('https://') else '作者による自作')
    return f'''<article id="{tag}" data-line="{tag[:2]}" data-key="{tag} {name} {maker}">
    <div class="art"><img width="62" height="75" alt="{tag} {name}" src="data:image/png;base64,{uri}"></div>
    <div class="info"><div class="id">{tag}</div><h3>{name}</h3><p>作者　{maker}</p><p>{where}</p>
    <p><a href="{original}">{title} ↗</a></p>
    <p><a class="license" rel="license" href="{item["licence"]}">CC BY-SA 4.0 ↗</a>
    <time datetime="{item['ts']}">{item['ts'][:10]}</time></p></div></article>'''

def render(records, cache, destination):
    if not records:
        raise ValueError('no station artwork included')
    rows=''.join(card(r,cache) for r in records)
    css=Path(__file__).with_name('credits.html').read_text()
    result=css.replace('<!-- CARDS -->',rows).replace('<!-- COUNT -->',str(len(records)))
    if result.count('data:image/png;base64,')!=len(records) or not all(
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
    render(sources(),args.cache,args.output)
