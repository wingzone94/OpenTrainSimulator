# 車両モデルの評価基準

対象はRC3の運転・対向・留置・補機。編成の長さ、番台、更新、塗装、車体の参照先が異なるものを区別する。同一車体を使う複数の運用も別々に照合する。ユーザー提供の比較画像は反射の連続性、灯具の奥行き、計器・内装の密度と読める表示の参考に限る。鉄道車両の寸法根拠には使わない。

|項目|満点|確認内容と共通の保留理由|
|---|---:|---|
|A 形状|25|図面の寸法、断面、屋根、前面、開口と車種別設備。連結面間距離と付属物を含む外接寸法の差を分離する。全車の実測値が未入手。|
|B 運転台・客室|20|操作器、速度・圧力計、画面、スイッチ、運転席、座席、吊り革、照明、案内器。機能、配置、視認性を着座位置・乗客視点で未検証。|
|C 機器|15|台車、車輪、床下、集電、空調、連結器、幌、灯具、ワイパー、継ぎ目。部分試作の裏側・各号車の対応を未確認。|
|D 材質|15|鋼・アルミ・塗装・ガラス・ゴム・樹脂・布の反射、粗さ、法線、透過。実機の昼夜・雨天・逆光を未確認。|
|E UV・表示|10|UVの有効範囲、密度、歪み、帯、車番、種別、行先。動的表示や各倍率の可読性は未確認。|
|F 性能|10|三角形数、LOD、共有、遠景、VRAM、フレーム時間。Cook後の実測と切替比較が必要。|
|G 整合性|5|法線、軸、縮尺、扉、連結、運転機能、UE4.27.2。実行時の向き、操作、アニメーションを未確認。|

今回の点は**証拠で確認できた最低点**。評価対象の車体、付帯する個別運転台・帯の全てで、UV両軸に広がりがあればEに1、L1とL2のFBXが追跡されていればFに1、有限座標と単位法線（長さ誤差0.01以内）を確認できればGに1を計上する。OTD3のUV代替配列と未確認のLODには加点しない。残りは保留。これらの点から見た目の良否は推定できない。陰影変更の画素差や反復回数に加点しない。静的証拠だけの自動採点では最高3点。実車一致の最終評価には全項目の個別の裏付けが必要。

## 検証と採用

1. 同じ編成・撮影時期を画像検索し、出典、観察点と推定寸法を記録する。写真をモデルや公開アーカイブに取り込まない。実測、図面、写真推定を区別する。
2. 正面、側面、背面、前後45度、屋根、床下、台車、運転台、客室、実編成、対向の12視点で原形と候補を同じ露出・照明・画角・姿勢で比較する。断面、単体、車体の並び図は補助資料。カメラが塞がれた画像、動的部品が欠けた画像は再撮影する。
3. 作業ごとに別ディレクトリに保存。退行した候補は採用せず以前の最良版からやり直す。元アセットを既定に保つ。試作と本番を分離し、技術・目視の両方で改善した場合だけ最高値を更新する。
4. [容量基準](ASSET_BUDGET.md)の広域推奨12 GB、上限16 GB、車両・運転台・客室目安1.5〜2.0 GBを確認。Intel Mac／MetalとWindowsで同じダイヤ、走行位置、天候、画質でLODの破綻、GPU/CPU時間、VRAM、ロード、入力・扉・灯火を比較。1 mをUEの100 cmで検証。未測定FPSの保証はしない。
5. 未検証があれば満点不可。形式ごとに100点かつ実機検証完了の場合だけ COMPLETED。架空の留置車は実車一致を認定しない。低得点を他車の平均で相殺しない。

## 第2回の再検査

空の作業用ディレクトリを R とする。以下はリポジトリ直下で実行する。中間ファイルはソースを変えるたび新しい場所に出力する。

```bash
R=$(mktemp -d)
T=Tools/RailArt
mkdir -p "$R"/{base,first,final,comparison,Textures}
git archive ab4efae "$T/PhotoFleet" | tar -x -C "$R/base"
git archive 4c0c4ae "$T/PhotoFleet" | tar -x -C "$R/first"
for s in base first final; do
  src="$R/$s/$T/PhotoFleet"
  if [ "$s" = final ]; then src="$T/PhotoFleet"; fi
  xargs -n 16 node "$T/quality_stream.cjs" "$src" "$R/$s" < "$T/quality_modules.txt"
done
g++ -O3 -shared -fPIC "$T/audit_raster.cpp" -o "$R/draw.so"
export OPENBLAS_NUM_THREADS=1
xargs -n 16 python "$T/quality_compare.py" "$R" "$R/draw.so" < "$T/quality_modules.txt"
cp Art/Textures/Regional_*.png "$R/Textures/"
xargs -n 12 blender -b -t 1 --python-exit-code 1 -P "$T/quality_fbx.py" -- "$R/FBX" < "$T/quality_modules.txt"
```

別系統の車体は quality_bake.py と quality_od.py の旧版を R の親の bake、新版を R/bakenew に置く。3268Fは保存済みの作業用blendに quality_export.py を実行してから obj_to_otm.py で変換する。原本を出力先にしない。

```bash
python "$T/quality_import.py" "$R" > "$R/others"
xargs python "$T/quality_compare.py" "$R" "$R/draw.so" < "$R/others"
python "$T/quality_round2.py" "$R"
```

quality_round2.py は第2回の記録を保持し、比較画像の索引を再構築する。次の改修では新しい回として記録する。車窓は旧版と候補の独立したコピー直下から同じ quality_street.py を Blender -b -P で実行。住宅地の固定カメラに加え、実機で曲線・駅進入・高架・トンネル出口の走行中に近景のちらつき、反射、遮蔽、遠景の切替を確認する。
