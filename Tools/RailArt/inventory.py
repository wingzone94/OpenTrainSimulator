"""Update only OpenTrain-generated assets. Don't use file presence to approve rights."""
import csv
from pathlib import Path
from hashlib import sha256
root=Path(__file__).resolve().parents[2]
ledger=root/'docs/asset_ledger.csv'
def digest(p):
    return sha256(p.read_bytes()).hexdigest()
def main():
    with ledger.open(encoding='utf8',newline='') as f:
        reader=csv.DictReader(f); keys=reader.fieldnames; entries=list(reader)
    existing={r['source_uri']:r for r in entries}
    source='Source/OTGame/Private/Drive/OTWorld.cpp'
    pending=[]
    for p in sorted((root/'Content/OT').rglob('*.uasset')):
        if p.parent.name in ('Fleet','Validation','Audio','Railway') or p.stem in (
            'M_OT_River','M_OT_StationPanel','M_OT_Glass','M_OT_Coachwork','M_OT_TrackBed','M_OT_Headboard','M_OT_Leaf','M_OT_Enamel','M_OT_Panorama') or p.stem.startswith(
                ('T_OT_PlatformPanels','T_OT_SobuBoards','T_OT_Fleet_','T_OT_Sky','T_OT_Sign','T_OT_CarSigns','T_OT_Railway')):
            pending.append(p.relative_to(root).as_posix())
    profiles=['Source/OTGame/Private/Drive/'+name+'.inl'
              for name in ('SobuHeading','Relief','RailMapData','KosugiBlocks')]
    for path in [source]+pending+profiles:
        p=root/path; h=digest(p)
        if path in existing and existing[path]['sha256']==h:
            continue
        if path in existing:
            entry=existing[path]
        else:
            entry=dict(asset_id='ot_railart_'+p.stem.lower(),source_uri=path,pack_id='m6_original',
                       creator='OpenTrainSimulator (procedural)',rights_holder='Personal / OpenTrainSimulator',
                       license='Original-Personal-Only',modification_scope='Private project',
                       redistribution_scope='No public redistribution',
                       permission_evidence='Tools/RailArt + Source/OTGame/Private/Art (original, no imported photos)')
            entries.append(entry)
        if p.name=='KosugiBlocks.inl':
            entry.update(pack_id='ot_geography',creator='国土交通省 / OpenTrainSimulator',
                rights_holder='国土交通省ほか',license='PLATEAU Site Policy 3 / PDL 1.0, pending review',
                permission_evidence='https://www.mlit.go.jp/plateau/site-policy/',
                attribution='国土交通省「3D都市モデル（Project PLATEAU）川崎市（2022年度）」を加工して作成 https://www.geospatial.jp/ckan/dataset/plateau-14130-kawasaki-shi-2022',
                modification_scope='Offline LOD1 station-local placement of seven proxy buildings. docs/Revision2/Route.md')
        if p.name in ('SobuHeading.inl','RailMapData.inl'):
            entry.update(pack_id='ot_geography',creator='国土交通省 / OpenTrainSimulator',
                rights_holder='国土交通省',license='CC BY 4.0',
                permission_evidence='https://nlftp.mlit.go.jp/ksj/gml/datalist/KsjTmplt-N02-2025.html',
                attribution='国土交通省 国土数値情報（鉄道データ）2025年を加工して作成',
                modification_scope='Resampled station directions, smoothed compressed travel, docs/Revision2/Route.md')
        if p.name=='Relief.inl':
            entry.update(pack_id='ot_geography',creator='国土地理院 / OpenTrainSimulator',
                rights_holder='国土地理院',license='GSI data terms, private use',
                permission_evidence='https://maps.gsi.go.jp/help/intro/general/tetuduki.html',
                attribution='国土地理院 地理院タイル（標高タイル）を加工して作成',
                modification_scope='Relative cross sections, docs/Revision2/Route.md')
        if p.stem=='T_OT_PlatformPanels':
            entry.update(creator='OpenTrainSimulator, independently typeset station information',
                rights_holder='Individual letterforms retained by their respective owners',
                license='Personal only / OFL typefaces. No operator endorsement or release clearance.',
                permission_evidence='docs/Revision2/Stations.md, Tools/RailArt/station_panels.csv',
                attribution='BIZ UDGothic Bold, Inter, Noto Sans CJK. Images inspected only.')
        if p.stem=='T_OT_SobuBoards':
            entry.update(creator='OpenTrainSimulator, original lettering and graphics',
                license='Private graphics with BIZ UDGothic Bold (SIL OFL) text',
                permission_evidence='Tools/RailArt/headboards.py + Tools/RailArt/sobu_boards.py',
                attribution='BIZ UDGothic Bold (Morisawa), text rasterized, no source font in this sheet')
        if p.stem.startswith("S_OT_OnceNext_"):
            entry.update(pack_id='ot_voicevox_pilot',creator='VOICEVOX:玄野武宏',
                rights_holder='VOICEVOX / VirVox Project (see individual terms)',
                license='VOICEVOX terms + 玄野武宏 individual terms',
                permission_evidence='docs/Revision2/Voice.md',
                attribution='VOICEVOX:玄野武宏',modification_scope='Sentence synthesis, ducking, private playback',
                redistribution_scope='Private build only. No engine or model redistribution')
        entry.update(sha256=h,logo_check='pending',reviewer='',reviewed_at='',status='pending')
    with ledger.open('w',encoding='utf8',newline='') as f:
        writer=csv.DictWriter(f,fieldnames=keys);writer.writeheader();writer.writerows(entries)
    print('Inventory:',len(entries),'including',len(pending),'RailArt assets')
if __name__=='__main__':main()
