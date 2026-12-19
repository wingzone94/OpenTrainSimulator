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
            'M_OT_Glass','M_OT_Coachwork','M_OT_TrackBed','M_OT_Headboard','M_OT_Leaf','M_OT_Enamel','M_OT_Panorama') or p.stem.startswith(
                ('T_OT_Fleet_','T_OT_Sky','T_OT_Sign','T_OT_CarSigns','T_OT_Railway')):
            pending.append(p.relative_to(root).as_posix())
    for path in [source]+pending:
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
    if (root/'Content/OT/Textures/T_OT_StationNumbers.uasset').is_file():
        from station_art import record_inventory
        record_inventory()
    print('Inventory:',len(entries),'including',len(pending),'RailArt assets')
if __name__=='__main__':main()
