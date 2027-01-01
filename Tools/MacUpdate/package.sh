#!/bin/bash
# Run from the project root after Stage, before signing the archive.
set -euo pipefail
src=$1
helper=$2
icon=$3
licenses=$4
pkg=$5
test -f "$src/Contents/Info.plist" && test -x "$helper"
test -s "$icon" && test -d "$licenses"
mkdir "$pkg"
folder="$pkg/OpenTrain Simulator Mac"
mkdir "$folder"
app="$folder/OpenTrain Simulator.app"
cp -cRp "$src" "$app"
contents="$app/Contents"
game="$contents/UE4/OpenTrainSimulator"
test -s "$game/Content/Paks/OpenTrainSimulator-MacNoEditor.pak"
test -d "$game/Binaries/Mac" && test -d "$contents/UE4/Engine/Binaries/Mac"
for role in End Rear Mid Pan Leaf; do
    cmp "Data/Od3000/$role.otm" "$game/Data/Od3000/$role.otm"
done
mkdir -p "$contents/Helpers"
cp "$helper" "$contents/Helpers/OTUpdate"
for name in OpenTrainSimulator Application; do
    cp "$icon" "$contents/Resources/$name.icns"
done
python3 - "$contents/Info.plist" <<'PY'
import sys, plistlib
from pathlib import Path
path=Path(sys.argv[1])
info=plistlib.loads(path.read_bytes())
assert info['CFBundleExecutable']=='OpenTrainSimulator-Mac-Shipping'
info.update(CFBundleName='OpenTrain Simulator',CFBundleDisplayName='OpenTrain Simulator',
            CFBundleDevelopmentRegion='ja',CFBundleIconFile='OpenTrainSimulator',
            CFBundleShortVersionString='0.9.0',CFBundleVersion='0.9.9',
            OTRelease='RC5',OTReleaseTag='v0.9.0-rc.5')
path.write_bytes(plistlib.dumps(info))
PY
python3 Tools/RailArt/credits.py "$folder/素材クレジット.html"
node Tests/Routes/check_credits.cjs "$folder/素材クレジット.html"
mkdir "$folder/FontLicenses"
cp Data/Fonts/*-OFL.txt "$licenses/BIZUDGothic-OFL.txt" "$licenses/NotoSansCJK-OFL.txt" "$folder/FontLicenses/"
cp Tools/MacUpdate/START.md "$folder/はじめに.md"
mkdir -p "$contents/Resources/Credits"
# macOS bsdtar decomposes kana marks. CodeResources matches path bytes,
# so keep the Japanese names outside the seal and use ASCII inside it.
cp -R "$folder/FontLicenses" "$contents/Resources/Credits/"
cp "$folder/素材クレジット.html" "$contents/Resources/Credits/credits.html"
cp "$folder/はじめに.md" "$contents/Resources/Credits/start.md"
python3 - "$app" <<'PYTHON'
from pathlib import Path
import sys, unicodedata
app = Path(sys.argv[1])
for item in app.rglob('*'):
    path = str(item.relative_to(app))
    if unicodedata.normalize('NFD', path) != path:
        raise SystemExit('Name will change in bsdtar: ' + path)
PYTHON
codesign --force --sign - --timestamp=none "$contents/Helpers/OTUpdate"
codesign --force --sign - --timestamp=none "$app"
codesign --verify --deep --strict --verbose=2 "$app"
