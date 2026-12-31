"""Static regression checks for the passenger-facing names-only policy."""
import csv,re,unittest,unicodedata
from pathlib import Path

ROOT=Path(__file__).resolve().parents[2]
GAME=ROOT/'Source/OTGame'
ART=ROOT/'Tools/RailArt'
CODES=re.compile(r'(?<![a-zA-Z])(?:J[OBSKTYCNEU]|KK|TY|SO|MM|KS|SMR|EN|MG|CM|TR|T)[ -]?\d{2}(?!\d)|(?<![a-zA-Z])(?:TYO|MKG|KWS|SGW|TTK|YHM|OFN|SMB|OSK)(?![a-zA-Z_])')

def passenger_text(path, line):
    text=unicodedata.normalize('NFKC',line)
    text=re.sub(r'https?://\S+|\b[0-9a-fA-F]{24,}\b','',text)
    if path==Path('Source/OTGame/Private/Drive/BranchStock.h'):
        # This exact asset identifier is a Train.mesh field, not Train.name.
        # Never remove other fields, including the passenger-facing code/name.
        m=re.fullmatch(r'\s*\{data::TrainSeries::Tokyu5050,"[^"]*","[^"]*",\d+,(?:[0-9.]+,){3}\d+,("T50A"),(?:0x[0-9a-fA-F]+|\d+)\},\s*',text)
        if m:text=text[:m.start(1)]+text[m.end(1):]
    elif path==Path('Source/OTGame/Private/Drive/BranchGeometry.inl'):
        # This geometry initializer's trailing model-ID comment is not UI text.
        text=re.sub(r'^(\s*\{\{[0-9.f,{} -]+\}\},)\s*// T50A\s*$',r'\1',text)
    if path.name=='city_tables.py':text=re.sub(r' [A-Z] (?=\d+\.\d)',' ',text) # platform side, then the place in km
    return text

class Names(unittest.TestCase):
    def test_passenger_strings(self):
        for root,suffixes in ((GAME,{'.h','.inl','.cpp','.mm','.cs'}),
                    (ART,{'.py','.html','.csv','.cjs'}),(ROOT/'Tools/Routes',{'.py','.html'}),
                    (ROOT/'Tools/Revision2', {'.py','.html','.cjs'})):
            for p in root.rglob('*'):
                if p.suffix not in suffixes:continue
                # Use literal word boundaries, not substrings in hashes.
                for n,line in enumerate(p.read_text().splitlines(),1):
                    text=passenger_text(p.relative_to(ROOT),line)
                    self.assertIsNone(CODES.search(text),f'{p.name}:{n} {text[:120]}')

    def test_no_icon_loading(self):
        for p in GAME.rglob('*'):
            if p.suffix not in ('.h','.cpp','.inl','.cs'):continue
            self.assertNotRegex(p.read_text(),
                r'NumberIcon|[Uu]seStationNumbers|TransferNumbers|StationNumbers|TransferSlots|stationHub|transferHub|oticons|OTNumbers|T_OT_StationNumbers|NumberSheet|IconEnabled',
                p.name)
        for name in ('jo_sources.csv','number_atlas.cpp','station_art.py','transfer_art.py','transfer_atlas.cpp','transfer_sources.csv'):
            self.assertFalse((ART/name).exists())
        self.assertNotIn('LocalImports/Numbering',(ROOT/'Tests/Packaging/check_assets.py').read_text())
        self.assertFalse((ROOT/'Data/Transit/transfer.oticons').exists())
        self.assertFalse((ROOT/'Content/OT/Textures/T_OT_StationNumbers.uasset').exists())

    def test_sign_register(self):
        with (ART/'station_panels.csv').open() as f:
            rows=list(csv.DictReader(f))
        self.assertEqual(len(rows),32)
        self.assertEqual(set(rows[0]),{'ja','kana','en','ko','zh','shape','photo'})
        self.assertEqual(len(set(r['ja'] for r in rows)),32)
        names=re.findall(r'^    "([^"]+)",$',(GAME/'Private/Drive/StationNames.h').read_text(),re.M)
        self.assertEqual(len(names),56)
        self.assertEqual([r['ja'] for r in rows],names[:28]+[names[32]]+names[34:37])
        self.assertTrue(all(all(r.values()) for r in rows))
        route=(GAME/'Private/Drive/AreaDiagram.h').read_text()
        self.assertEqual(route.count('東西線'),1)
        self.assertIn('LowText("東西線",',route)
        changes=re.findall(r'r\.add\("([^"]+)",0x[0-9a-f]+\)',(GAME/'Private/Drive/Transfers.h').read_text())
        self.assertGreater(len(changes),56)
        for change in changes:self.assertNotRegex(change,r'[A-Za-z0-9]')
        self.assertIn('空港第２ビル',names)
        self.assertIn('中央・総武線各駅停車',changes)

    def test_detection(self):
        self.assertTrue(CODES.search('J'+'O'+'01'))
        self.assertTrue(CODES.search(unicodedata.normalize('NFKC','ＭＫＧ')))
        for s in ('E235系1000番台','N700S','113系','東京','総武本線','1243S'):
            self.assertIsNone(CODES.search(s))


    def test_exact_internal_model_exemption(self):
        stock=Path('Source/OTGame/Private/Drive/BranchStock.h')
        geometry=Path('Source/OTGame/Private/Drive/BranchGeometry.inl')
        row='    {data::TrainSeries::Tokyu5050,"tokyu5050","東急5050系",8,31400.,0.9,20.,4,"T50A",0x52},'
        self.assertIsNone(CODES.search(passenger_text(stock,row)))
        for bad in ('T50','T50A','Ｔ５０'):
            self.assertIsNotNone(CODES.search(passenger_text(stock,row.replace('東急5050系',bad))))
            self.assertIsNotNone(CODES.search(passenger_text(stock,row.replace('tokyu5050',bad))))
            self.assertIsNotNone(CODES.search(passenger_text(Path('Source/OTGame/Private/Foo.cpp'),'"'+bad+'"')))
        line='    {{20.f,1.41f,.65f,13.8f,4,{-7.51f,-2.71f,2.09f,6.89f}}, {20.f,1.41f,.65f,13.8f,4,{-7.2f,-2.4f,2.4f,7.2f}}}, // T50A'
        self.assertIsNone(CODES.search(passenger_text(geometry,line)))
        self.assertIsNotNone(CODES.search(passenger_text(geometry,line+' T50')))
        self.assertIsNotNone(CODES.search(passenger_text(geometry,'const char* Label = "T50A";')))
        self.assertIsNotNone(CODES.search(passenger_text(stock,row.replace('"T50A"','"T50"'))))
        self.assertIsNotNone(CODES.search(passenger_text(stock,row.replace('Tokyu5050,','Tokyu5050_Renewal,'))))

if __name__=='__main__':unittest.main()
