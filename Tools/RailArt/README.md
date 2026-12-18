# 車両・沿線の原本とインポート

Blender 4.5 LTS の Python で形状を定義する。車体中心が原点、進行方向 +X、右 +Y、レール上面 Z=0、設計単位 m。Blender への記録時に Y を反転し、1単位 1cm とする。ゲーム用の出力は FBX。UE 4.27.2 のエディタコマンドレットで3段階のメッシュを統合する。参照写真・市販ゲーム・録音素材はインポートしない。技術資料と観察記録は [車両](../../docs/AstraVisualPlan.md) と [対向列車](../../docs/AstraTrafficPlan.md) に分ける。

Mac で本体のルートから、出力ごとに新しい検査用ディレクトリを指定する。UEのエディタビルドが必要。

```sh
python3 Tools/RailArt/pipeline_mac.py maps Saved/MapCheck
python3 Tools/RailArt/pipeline_mac.py build Saved/BaseCheck --parts base
python3 Tools/RailArt/pipeline_mac.py import Saved/ImportCheck --surfaces
python3 Tools/RailArt/inventory.py
python3 Tests/Packaging/check_assets.py --inventory-only --ue-root '/Users/Shared/Epic Games/UE_4.27'
```

- `Art/*.blend` で部品別の頂点グループを選択できる。テクスチャは相対参照する。個別編集は原本を別名で保存してから行う。生成し直すと同名のファイルは更新される。
- UV0 は色・発光マスク、法線、AO/粗さ/金属度で共用。スウォッチ内に余白をとり、頂点色の遮蔽を組み合わせる。透明なガラスは別スロット。屋外の空は専用の全天周メッシュとパノラマで描画する。
- `Art/Calibration.blend` の Gauge は 100×60×35 cm。UE側の寸法チェックに用い、検証用データは製品パックから外す。
- 形状を生成する Python は Blender MCP がない環境でも実行できる。MCP を使う際は新規起動した Blender で N パネルの **Connect to MCP server** を使い、終了時に切断する。ユーザーのプロジェクトに勝手に接続しない。ローカルループバック、外部通信サービス無効、手動起動を使用。実測した組み合わせは Blender 4.5.17 LTS、[MCP for Blender 2.6.7](https://pypi.org/project/mcp-for-blender/2.6.7/)、アドオン 2.9、protocol 22。Codex 設定名は blender。登録後の起動で反映する。
- `inventory.py` は検査対象のハッシュを更新する。変更された資産に自動で権利審査の合格を付けない。
