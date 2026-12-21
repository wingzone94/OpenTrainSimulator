import csv,hashlib,json,plistlib,struct,unittest
from tempfile import TemporaryDirectory
from pathlib import Path
from asset_budget import (GB,PROFILES,CATEGORIES,parser,audit,read_candidate,logs,
                          classify,budget,aggregate,retired,row,board_issues,OBSOLETE_BOARDS,BOARD_TEXTURES)
from pak_catalog import catalog,MissingCatalog

def pack(path,files):
    """Tiny UE4.27-style plain fixture with full directory index."""
    def s(s):
        b=s.encode()+b'\0'
        return struct.pack('<i',len(b))+b
    payload=b''
    blob=b''
    by={}
    for name,v in files.items():
        root,file=name.rsplit('/',1)
        by.setdefault(root+'/',[]).append((file,len(blob)))
        blob+=struct.pack('<III',0xe0000000,len(payload),len(v))
        payload+=struct.pack('<qqqI20sBI',0,len(v),len(v),0,hashlib.sha1(v).digest(),0,0)+v
    dirs=struct.pack('<i',len(by))
    for name,items in by.items():
        dirs+=s(name)+struct.pack('<I',len(items))
        for file,pos in items:dirs+=s(file)+struct.pack('<i',pos)
    root=s('../../../')+struct.pack('<iqii',len(files),0,0,1)
    tail=struct.pack('<i',len(blob))+blob+struct.pack('<i',0)
    root+=struct.pack('<qq20s',len(payload)+len(root)+36+len(tail),len(dirs),hashlib.sha1(dirs).digest())+tail
    info=bytes(17)+struct.pack('<IIqq20s',0x5a6f12e1,11,len(payload),len(root),hashlib.sha1(root).digest())+bytes(160)
    path.write_bytes(payload+root+dirs+info)

class AssetAudit(unittest.TestCase):
    def test_coupling_audio_is_charged_once_per_ordered_pair(self):
        entries=[]
        for route, pairs in (
                ('宇野みなと線',[(a,b) for a in ('U113','U115','U227') for b in ('U113','U115','U227')]),
                ('御殿場線',[('G211','G313'),('G313','G211')])):
            for a,b in pairs:
                for sound in ('Hard','Lock'):
                    name=f'Content/OT/Audio/S_OT_OnceLink_{a}_{b}_{sound}.uexp'
                    item=row('Shipping',name,100)
                    self.assertEqual((item['category'],item['route'],item['kind']),(CATEGORIES[5],route,'音源'))
                    self.assertIn('→',item['series'])
                    self.assertEqual(item['note'],'連結音・'+('成功' if sound=='Lock' else '強い接触'))
                    entries.append(item)
        self.assertEqual(len({item['series'] for item in entries}),11)
        results=list(aggregate(entries,'extended'))
        self.assertEqual(sum(e['logical_bytes'] for e in results if e['dimension']=='series'),2200)
        self.assertEqual(sum(e['logical_bytes'] for e in results if e['dimension']=='route'),2200)
        for sound in ('FleetFXHornWest','FleetFXOnceOpenWest','FleetFXOnceShutWest'):
            self.assertEqual(row('Shipping','Content/OT/Audio/S_OT_'+sound+'.uasset',7)['common'],1)

    def test_regional_stock(self):
        for part,route,series in [
            ('MeetT3020_End','相鉄本線','東急3020系'),
            ('MeetT3000R_Mid','相鉄本線','東急3000系（リニューアル塗装）'),
            ('RSO_S20000_3','相鉄本線','相鉄20000系'),
            ('RSO_T3020_Cab','相鉄本線','東急3020系'),
            ('RSO_T50504000_Mid','相鉄本線','東急5050系4000番台'),
            ('RSO_EbinaBlue_Cab','相鉄本線','海老名・青帯留置車'),
            ('RSO_EbinaRed_Mid','相鉄本線','海老名・展望留置車'),
            ('RSO_J681_End','ハピラインふくい','681系'),
            *((k,'ハピラインふくい','521系') for k in ('R521_M','HF_Rapid','Cab521','IR521_Leaf','JR521_Band')),
        ]:
            for ext in ('.uasset','.uexp'):
                r=classify('OpenTrainSimulator/Content/OT/Fleet/SM_OT_'+part+ext)
                self.assertEqual(r[:4],(CATEGORIES[1],route,series,'メッシュ'))
        shared=row('Shipping','Content/OT/Textures/T_OT_Regional_ORM.ubulk',42)
        self.assertEqual((shared['category'],shared['common']),(CATEGORIES[1],1))
        self.assertEqual(classify('Content/OT/Materials/M_OT_Regional.uasset')[:3],(CATEGORIES[1],'共通','共通'))

    def test_regional_platforms(self):
        for tag,route in [('Hapi','ハピラインふくい'),('Sotetsu','相鉄本線')]:
            for ext in ('.uasset','.ubulk','.uexp'):
                r=classify('OpenTrainSimulator/Content/OT/Textures/T_OT_'+tag+'Panels'+ext)
                self.assertEqual(r[:4],(CATEGORIES[3],route,'共通','テクスチャ'))

    def test_legacy_uno_rolling_stock(self):
        with TemporaryDirectory() as tmp:
            root=Path(tmp)
            folder=root/'Contents'
            folder.mkdir()
            pack(folder/'Mac.pak',{'OpenTrainSimulator/Content/OT/Fleet/SM_OT_RSO_B3U223_End.uasset':b'Uno'})
            for release,expected in (('Beta3','223系5000番台'),('Beta4','223系0番台')):
                (root/'Contents/Info.plist').write_bytes(plistlib.dumps({'OTRelease':release}))
                _,records,_=read_candidate(root,'extended')
                self.assertEqual([r['series'] for r in records if r['path'].endswith('.uasset')],[expected])

    def test_extension_ownership(self):
        for part,line,series in (
                ('B3U115_End','宇野みなと線','115系 D編成'),
                ('B3U113_Mid','宇野みなと線','113系 B編成'),
                ('B3U223_Return','宇野みなと線','223系0番台'),
                ('B3U227_Desk','宇野みなと線','227系500番台 Urara'),
                ('B3RSE_Upper','御殿場線','小田急20000形 RSE'),
                ('B3N233_Urawa','根岸線','京浜東北線 E233系1000番台'),
                ('B3A131_Leaf','成田線','E131系0番台'),
                ('OdaJoban_End','相鉄本線','E233系2000番台')):
            self.assertEqual(classify('Content/OT/Fleet/SM_OT_RSO_'+part+'.uexp')[:4],
                             (CATEGORIES[1],line,series,'メッシュ'))
        for stem in ('Auto','Crew','Next','Approach'):
            self.assertEqual(classify('Content/OT/Audio/S_OT_Once'+stem+'_hp_nanjo.uasset'),
                             (CATEGORIES[5],'ハピラインふくい','共通','音源','車内放送'))
        for area in ('East','West'):
            self.assertEqual(classify('Content/OT/Textures/T_OT_'+area+'Panels.uasset')[:2],(CATEGORIES[3],'共通'))

    def test_caps(self):
        for scope,rec,mx in [('short',3,5),('standard',8,12),('extended',12,16)]:
            self.assertEqual(budget(scope,rec*GB)['status'],'WITHIN')
            self.assertEqual(budget(scope,mx*GB)['status'],'REVIEW')
            self.assertTrue(budget(scope,mx*GB+1)['limit_exceeded'])
            if scope in PROFILES:self.assertEqual(sum(PROFILES[scope]),rec)
    def test_owners(self):
        for path,cat,kind,series in [
            ('Audio/S_OT_Crawl113.uexp',5,'音源','113系'),
            ('Fleet/SM_OT_OppE2337000_Front.uasset',1,'メッシュ','E233系7000番台'),
            ('Fleet/SM_OT_RE235_Green5.uexp',1,'メッシュ','E235系1000番台'),
            ('Textures/T_OT_PlatformPanels.ubulk',3,'テクスチャ','共通'),
            ('Fleet/SM_OT_LandTamaTower.uexp',2,'メッシュ','共通'),
            ('Fleet/SM_OT_LandHill.uexp',4,'メッシュ','共通')]:
            c,r,f,k,n=classify('OpenTrainSimulator/Content/OT/'+path)
            self.assertEqual((c,k,f),(CATEGORIES[cat],kind,series))
    def test_payload(self):
        with TemporaryDirectory() as temp:
            d=Path(temp);p=d/'game.pak'
            pack(p,{'OpenTrainSimulator/Content/OT/Audio/S_OT_Rain.uexp':b'OggS\0\1vorbis',
                    'OpenTrainSimulator/Data/Fonts/x.ttf':b'abc','Engine/Content/fonts/y.ttf':b'abc'})
            (d/'MacOS').write_bytes(b'exe')
            report,rows,files=read_candidate(d,'extended')
            self.assertEqual(report['members'],3)
            self.assertEqual(report['vorbis_groups'],1)
            self.assertEqual(report['logical_bytes'],p.stat().st_size+3)
            self.assertEqual(sum(bool(r['duplicate_of']) for r in rows),1)
            for dim in ('category','route','series','kind','common','total'):
                self.assertEqual(sum(x['logical_bytes'] for x in aggregate(rows,'extended') if x['dimension']==dim),report['logical_bytes'])
            corrupted=bytearray(p.read_bytes())
            corrupted[-223]^=1
            p.write_bytes(corrupted)
            with self.assertRaises(MissingCatalog):catalog(p)
            info,rows,_=read_candidate(d,'extended')
            self.assertTrue(info['issues'])
            self.assertEqual(info['logical_bytes'],report['logical_bytes'])
    def test_old_payload_and_missing_companion(self):
        signs=[row('Shipping','Content/OT/Textures/'+name+ext,128)
               for name in BOARD_TEXTURES for ext in ('.uasset','.uexp')]
        self.assertEqual(board_issues(signs),[])
        self.assertEqual(board_issues(signs[:4]), sorted('missing: '+t for t in BOARD_TEXTURES[2:]))
        # Every atlas needs its header and its own export. An export for a
        # different line must not be counted as the missing companion.
        for i,name in enumerate(BOARD_TEXTURES):
            for missing in (2*i,2*i+1):
                self.assertEqual(board_issues(signs[:missing]+signs[missing+1:]),['missing: '+name])
                partial=signs.copy()
                partial[missing]=dict(signs[missing],logical_bytes=0)
                self.assertEqual(board_issues(partial),['missing: '+name])
            bulk=signs.copy()
            bulk[2*i+1]=row('Shipping','Content/OT/Textures/'+name+'.ubulk',512)
            self.assertEqual(board_issues(bulk),[])
        for old in OBSOLETE_BOARDS:
            signs[1]['digest']=old
            self.assertEqual(board_issues(signs),[signs[1]['path']])
        for size in (1,10**6,12*GB-1):
            self.assertEqual(budget('extended',size)['status'],'WITHIN')
    def test_retired(self):
        self.assertTrue(retired('Content/OT/Textures/T_OT_StationNumbers.ubulk'))
        self.assertTrue(retired('Data/Transit/transfer.oticons'))
        self.assertFalse(retired('Content/OT/Textures/T_OT_PlatformPanels.ubulk'))
    def test_audit_codes_and_sparse_overflow(self):
        with TemporaryDirectory() as temp:
            root=Path(temp)
            a=root/'App';e=root/'Editor';c=root/'Cook';o=root/'Audit'
            for p in (a,e,c):p.mkdir()
            for p in (e,c):(p/'SM_OT_Bogie.uasset').write_bytes(b'yes')
            cmd=['--build','test='+str(a),'--scope','short','--content',str(e),'--cooked',str(c),'--out',str(o),'--candidate']
            pak=a/'game.pak'
            pack(pak,{'OpenTrainSimulator/Data/Transit/transfer.oticons':b'old'})
            self.assertEqual(audit(parser().parse_args(cmd)),4)
            pack(pak,{'OpenTrainSimulator/Content/OT/SM_OT_Bogie.uasset':b'yes'})
            self.assertEqual(audit(parser().parse_args(cmd)),0)
            with (a/'oversize').open('wb') as f:f.truncate(5*GB+1)
            self.assertEqual(audit(parser().parse_args(cmd)),2)
            self.assertTrue(json.loads((o/'budget.json').read_text())['builds'][0]['limit_exceeded'])
            self.assertIn('NOT TESTED',(o/'runtime_memory.csv').read_text())
    def test_unsupported(self):
        with TemporaryDirectory() as temp:
            root=Path(temp)
            (root/'legacy.pak').write_bytes(b'unsupported')
            info,rows,_=read_candidate(root,'standard')
            self.assertEqual(len(info['issues']),1)
            self.assertEqual(rows[0]['logical_bytes'],11)
            (root/'LocalImports').mkdir()
            with self.assertRaises(ValueError):read_candidate(root,'standard')
    def test_memory(self):
        with TemporaryDirectory() as temp:
            root=Path(temp)
            (root/'health.jsonl').write_text('\n'.join(json.dumps({'group_rss_kib':n,'thermal':1}) for n in (0,1024,3072)))
            self.assertEqual(logs(root)['group_rss_peak_mib'],3)
            self.assertEqual(logs(root)['group_rss_median_mib'],2)
            self.assertEqual(logs(root)['memory_samples'],2)

if __name__=='__main__':unittest.main()
