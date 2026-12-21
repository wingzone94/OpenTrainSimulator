"""Check the apparent windscreen edge on matched in-game side photographs.

Use 1280 x 720 -OTVehicleStudy -OTCabProfiles captures. This inspects the
original PNG bytes. It does not transform images or estimate prototype angles.
"""
import argparse
import csv
from pathlib import Path
from statistics import median

from PIL import Image


def measure(path):
    with Image.open(path) as image:
        if image.size != (1280, 720) or image.mode not in ("RGB", "RGBA"):
            raise ValueError(f"{path.name}: expected RGB(A) screenshots at 1280 x 720")
        raw = image.load()

        def find(y, threshold):
            # At the standard camera position the first continuous dark
            # pixels here are at the front edge of the windscreen.
            for x in range(119, 269):
                if all(max(raw[x+d, y][:3]) <= threshold for d in (0, 1)):
                    return x
            raise ValueError(f"{path.name}: no leading edge on line {y}")

        def edges(threshold):
            # Exclude the roof curve, wiper crossing and protection bellows.
            return [median(find(mid+i, threshold) for i in range(-4, 5))
                    for mid in (196, 256)]

        upper, lower = edges(128)
        cross_check = edges(110)
        if any(abs(a-b) > 2 for a, b in zip((upper, lower), cross_check)):
            raise ValueError(f"{path.name}: ambiguous edge, check lighting and position")
    return upper, lower, upper - lower


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    parser.add_argument("--out", type=Path)
    args = parser.parse_args()
    rows = []
    for unit in ("113", "115", "227"):
        old = measure(args.folder / (unit + "-Beta4-Profile.png"))
        new = measure(args.folder / (unit + "-Profile.png"))
        print(unit, "old", old, "new", new)
        if abs(new[-1]) >= abs(old[-1]) or abs(new[-1]) > 5:
            raise ValueError(f"{unit}: windscreen outline needs review")
        rows.append([unit, 196, 256, *old, *new])
    if args.out:
        with args.out.open("w", encoding="utf-8-sig", newline="") as f:
            writer = csv.writer(f)
            writer.writerow(["形式", "上の行 y", "下の行 y", "Beta 4 上x", "Beta 4 下x",
                             "Beta 4 差px", "修正後 上x", "修正後 下x", "修正後 差px"])
            writer.writerows(rows)
    print("PASS 3 pairs of matched side-view outlines, screen pixels only")


if __name__ == "__main__":
    main()
