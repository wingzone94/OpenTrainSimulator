"""Update only OpenTrain-generated assets. Don't use file presence to approve rights."""
import csv,sys
from pathlib import Path
from hashlib import sha256
root=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(root))
from Tools.RailArt.runtime_assets import dependencies,runtime_record
ledger=root/'docs/asset_ledger.csv'
def digest(p):
    return sha256(p.read_bytes()).hexdigest()
def main():
    with ledger.open(encoding='utf8',newline='') as f:
        reader=csv.DictReader(f); keys=reader.fieldnames; entries=list(reader)
    # Beta 9 dropped precisely these files. Keep the tombstones and reject
    # other missing paths in check_assets, including mismatched hashes.
    with (root/'Reports/RegionalExpansion/RETIRED_AUDIO.csv').open() as history:
        retired={r['source_uri']:r['sha256'] for r in csv.DictReader(history)}
    entries=[r for r in entries if not (r['source_uri'].startswith('Content/OT/Audio/S_OT_Once')
             and retired.get(r['source_uri'])==r['sha256'] and not (root/r['source_uri']).exists())]
    with (root/'docs/Announcements/script.csv').open(encoding='utf-8-sig') as script:
        speaker={r['ファイル']:r['話者'] for r in csv.DictReader(script)}
    existing={r['source_uri']:r for r in entries}
    source='Source/OTGame/Private/Drive/OTWorld.cpp'
    pending=[]
    for p in sorted((root/'Content/OT').rglob('*.uasset')):
        if (p.parent.name=='Textures' and p.stem.endswith('Panels')) or p.parent.name in ('Fleet','Validation','Audio','Railway') or p.stem in (
            'M_OT_Regional','M_OT_River','M_OT_StationPanel','M_OT_Glass','M_OT_Coachwork','M_OT_TrackBed','M_OT_Headboard','M_OT_Leaf','M_OT_Enamel','M_OT_Panorama') or p.stem.startswith(
                ('T_OT_PlatformPanels','T_OT_EastPanels','T_OT_WestPanels','T_OT_SotetsuPanels','T_OT_HapiPanels','T_OT_SobuBoards','T_OT_Regional_','T_OT_Fleet_','T_OT_Sky','T_OT_Sign','T_OT_CarSigns','T_OT_Railway')):
            pending.append(p.relative_to(root).as_posix())
    profiles=['Source/OTGame/Private/Drive/'+name+'.inl'
              for name in ('SobuHeading','Relief','RailMapData','RegionalBearing','RegionalMapData','KosugiBlocks','BranchGeography','BranchTunnels','BranchLand','GradeSites','RoadCrossings')]
    profiles+=['Data/Routes/CabMap.bin']
    profiles+=['Source/OTGame/Private/Drive/'+name+'.inl'
              for name in ('PilotGeography','PilotBores','PilotLegs','PilotStops')]
    profiles+=['Data/Od3000/'+name+'.otm' for name in ('End','Rear','Mid','Pan','Leaf')]
    extra=set(dependencies(root))-set(profiles)
    for path in [source]+pending+profiles+sorted(extra):
        p=root/path; h=digest(p)
        # Resolve catalogue omissions even if the audio itself is unchanged.
        missing_actor=(p.stem.startswith('S_OT_Say') and p.stem[5:] in speaker
                       and existing.get(path,{}).get('creator')=='Unknown, not in current script')
        if path in existing and existing[path]['sha256']==h and not missing_actor and not (
                p.stem.startswith(('S_OT_Say','S_OT_Radio_')) and
                existing[path]['permission_evidence']!='docs/Revision2/Voice.md, docs/Announcements/script.csv, docs/Announcements/radio.csv'):
            continue
        if path in extra:
            entry=existing.get(path)
            if entry is None:
                entry=runtime_record(path)
                entries.append(entry)
            entry.update(sha256=h,logo_check='pending',reviewer='',reviewed_at='',status='pending')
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
        if p.suffix=='.otm':
            entry.update(asset_id='ot_od3000_'+p.stem.lower(),
                         permission_evidence='Tools/Odakyu3000/build_3268.py + obj_to_otm.py',
                         modification_scope='Original geometry for 3268F. No photographic textures.')
        if p.name.startswith('Pilot'):
            entry.update(pack_id='ot_geography',creator='国土交通省 / 国土地理院 / OpenTrainSimulator',
                rights_holder='国土交通省・国土地理院',license='N02 + GSI terms, RC4 application scope',
                permission_evidence='docs/REGIONAL_EXPANSION_PLAN.md',
                attribution='国土数値情報（鉄道データ N02-25）と地理院タイル（標高）を加工して作成',
                modification_scope='Derived chainage, headings, local terrain and trial infrastructure',
                redistribution_scope='RC4 application only. No raw tiles.')
        if p.name=='KosugiBlocks.inl':
            entry.update(pack_id='ot_geography',creator='国土交通省 / OpenTrainSimulator',
                rights_holder='国土交通省ほか',license='PLATEAU Site Policy 3 / PDL 1.0, pending review',
                permission_evidence='https://www.mlit.go.jp/plateau/site-policy/',
                attribution='国土交通省「3D都市モデル（Project PLATEAU）川崎市（2022年度）」を加工して作成 https://www.geospatial.jp/ckan/dataset/plateau-14130-kawasaki-shi-2022',
                modification_scope='Offline LOD1 station-local placement of seven proxy buildings. docs/Revision2/Route.md')
        if p.name in ('SobuHeading.inl','RailMapData.inl','RegionalBearing.inl','RegionalMapData.inl'):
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
        if p.name in ('BranchGeography.inl','BranchTunnels.inl'):
            entry.update(pack_id='ot_geography',creator='国土交通省 / 国土地理院 / OpenTrainSimulator',
                rights_holder='国土交通省・国土地理院',license='N02 + GSI terms. Local build only.',
                permission_evidence='docs/Navigation.md',
                attribution='国土数値情報（鉄道データ）と地理院タイル（標高と地図）を加工して作成',
                modification_scope='Relative heights, smoothed headings, approximate portal distances.')
        if p.name in ('BranchLand.inl','GradeSites.inl','RoadCrossings.inl','CabMap.bin'):
            entry.update(pack_id='ot_geography',creator='OpenTrainSimulator (offline geographic conversion)',
                rights_holder='OpenStreetMap contributors / 国土交通省 / 国土地理院',
                license='ODbL 1.0 for OSM, plus source-specific conditions. Local build only.',
                permission_evidence='docs/Navigation.md, docs/sources.csv, docs/NavigationRoads.csv',
                attribution='© OpenStreetMap contributors, OpenFreeMap, © OpenMapTiles, 国土数値情報、地理院タイルを加工',
                modification_scope='Station-normalised roads, land cover and offline navigation',
                redistribution_scope='No public distribution clearance')
        if p.name=='BranchLand.inl':
            entry['attribution']+='、国土交通省「土地利用細分メッシュ 2021年度」CC BY 4.0を加工'
            entry['permission_evidence']+=', docs/LandUseSources.sha256, https://nlftp.mlit.go.jp/ksj/gml/datalist/KsjTmplt-L03-b-2021.html'
        if p.name=='GradeSites.inl':
            entry['modification_scope']='Approximate road and rail intersection levels. See Tools/Routes/crossing_levels.py.'
        if p.stem.startswith('T_OT_') and p.stem.endswith('Panels'):
            entry.update(creator='OpenTrainSimulator, independently typeset station information',
                rights_holder='Individual letterforms retained by their respective owners',
                license='Personal only / OFL typefaces. No operator endorsement or release clearance.',
                permission_evidence='docs/Revision2/Stations.md, Tools/RailArt/branch_panels.py, Tools/RailArt/station_panels.csv',
                attribution='BIZ UDGothic Bold, Inter, Noto Sans CJK. Images inspected only.')
        if p.stem=='T_OT_SobuBoards':
            entry.update(creator='OpenTrainSimulator, original lettering and graphics',
                license='Private graphics with BIZ UDGothic Bold (SIL OFL) text',
                permission_evidence='Tools/RailArt/headboards.py + Tools/RailArt/sobu_boards.py',
                attribution='BIZ UDGothic Bold (Morisawa), text rasterized, no source font in this sheet')
        if p.stem.startswith('S_OT_FleetFX'):
            entry.update(creator='OpenTrainSimulator (synthesized audio)',
                permission_evidence='Tools/RailArt/stock_fx.py, synthesized without recordings',
                modification_scope='Horns and door movement, private playback')
        if p.stem.startswith('S_OT_OnceLink_'):
            entry.update(creator='OpenTrainSimulator (synthesized audio)',
                permission_evidence='Tools/RailArt/link_audio.py, original modal synthesis without samples',
                modification_scope='Coupling contact, separate arrival and parked unit, private playback')
        if p.stem.startswith(('S_OT_Say','S_OT_Radio_')):
            name=p.stem[5:]
            actor=speaker.get(name)
            if name.startswith('Radio_'):
                actor='AivisSpeech:'+{'C':'阿井田 茂','D':'yukyu','T':'fumifumi','P':'fumifumi'}[name.split('_')[1]]
            entry.update(pack_id='ot_speech',creator=actor or 'Unknown, not in current script',
                rights_holder=actor or 'Unknown',license='Individual voice model terms, pending review',
                permission_evidence='docs/Revision2/Voice.md, docs/Announcements/script.csv, docs/Announcements/radio.csv',
                attribution=actor or 'Voice provenance pending confirmation',
                modification_scope='Pre-rendered audio only, no engine or models',
                redistribution_scope='Pending per-file review')
            if actor=='自作の音':
                entry.update(creator='OpenTrainSimulator',rights_holder='OpenTrainSimulator',
                             license='Original audio, pending review',modification_scope='In-game sound')
        entry.update(sha256=h,logo_check='pending',reviewer='',reviewed_at='',status='pending')
    with ledger.open('w',encoding='utf8',newline='') as f:
        writer=csv.DictWriter(f,fieldnames=keys);writer.writeheader();writer.writerows(entries)
    print('Inventory:',len(entries),'including',len(pending),'RailArt assets')
if __name__=='__main__':main()
