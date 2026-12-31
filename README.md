# OpenTrain Simulator

日本の鉄道を舞台に、ダイヤに沿って列車を運転するシミュレーターです。運転台で停車位置を合わせたり、自動運転に切り替えて車窓や沿線の配線を眺めたりできます。

**[RC3 をダウンロード](https://github.com/wingzone94/OpenTrainSimulator/releases/tag/v0.9.0-rc.3)**　·　[最初の運転](#最初の運転)　·　[操作方法](#操作方法)　·　[開発資料](#開発資料)

![片瀬江ノ島駅を発車する前の小田急3000形。藤沢方の先頭車は3468](docs/images/odakyu-3268f.png)

*小田急江ノ島線で出発を待つ3000形3268編成。掲載画像はすべてRC3のIntel Mac実機画面です。*

## Mac版の入手と起動

**RC3 更新版7（0.9.7）** は Intel Mac 向けのプレリリースです。macOS 26.7.5、Intel Iris Plus、Metal で動作を確認しました。アプリはアドホック署名で、Appleの公証は受けていません。

1. [リリースページ](https://github.com/wingzone94/OpenTrainSimulator/releases/tag/v0.9.0-rc.3)の **Assets** から次の3ファイルを「ダウンロード」フォルダに保存します。名前は変更しないでください。
2. 8 GB以上の空き容量を確保し、リリースページの「展開方法」にあるコマンドをターミナルで実行します。チェックサムの照合、共通データの取り込み、署名の検証を順番に行います。
3. 検証完了後、Finderで選択された **OpenTrain Simulator.app** を開きます。初回は画面が出るまで45秒以上かかる場合があります。

| ファイル | 用途 |
| --- | --- |
| [OpenTrainSimulator-RC3-Mac-x86_64.tar.zst](https://github.com/wingzone94/OpenTrainSimulator/releases/download/v0.9.0-rc.3/OpenTrainSimulator-RC3-Mac-x86_64.tar.zst) | 共通データを含む0.9.6本体（約1.86 GB）。同じファイルをお持ちなら再利用できます。 |
| [OpenTrainSimulator-RC3-Mac-x86_64-097.tar.zst](https://github.com/wingzone94/OpenTrainSimulator/releases/download/v0.9.0-rc.3/OpenTrainSimulator-RC3-Mac-x86_64-097.tar.zst) | 0.9.7の更新分（約69 MB）。単独では起動できません。 |
| [SHA256SUMS-097.txt](https://github.com/wingzone94/OpenTrainSimulator/releases/download/v0.9.0-rc.3/SHA256SUMS-097.txt) | 上記2ファイルのSHA-256照合用。 |

> 展開にはZstandard対応の `tar` が必要です。検証に失敗したら起動を中止し、ファイル名と保存先を確認してください。GitHubの「Source code」は開発用です。

## 最初の運転

藤沢のスイッチバックを体験するなら、片瀬江ノ島から出発すると3駅で到着します。

1. タイトルの **「運転する」** から **「小田急江ノ島線」** を開きます。
2. **片瀬江ノ島 8時36分発・各駅停車 新宿行き** を選び、Enter で運転を始めます。ゲーム用に設定した架空の直通列車です。

6両編成の先頭は3468です。鵠沼海岸、本鵠沼を経て藤沢に到着すると、正面に車止めが見えます。停車中に反対側の運転台へ移り、3268を先頭に新宿方面へ発車します。運転台から見たドアの開く側も右から左へ変わります。

| 藤沢到着時 · 3468側 | 折り返し後 · 3268側 |
| --- | --- |
| ![藤沢駅の車止めと進行方向変更の案内](docs/images/fujisawa-arrival.png) | ![反対側の運転台から見た分岐と新宿方面の線路](docs/images/fujisawa-departure.png) |

### ほかのダイヤを試す

| 路線 | 列車 | 見どころ |
| --- | --- | --- |
| 小田急江ノ島線・小田原線 | 新宿 ⇄ 藤沢の快速急行 | 4000形10両で相模大野を経由。各駅停車との停車駅やホームの違いを楽しめます。 |
| 湘南新宿ライン | 高崎 ⇄ 小田原の特別快速、宇都宮 ⇄ 逗子の普通 | 恵比寿〜渋谷では山手線と並走します。小田原発高崎行きにはE233系3000番台を使用します。 |
| 相鉄・JR直通線 | 相鉄線内特急、埼京線内快速を含む直通列車 | 列車選択画面の「相鉄特急」「埼京線快速」の表示が目印です。 |

## 操作方法

運転中の主なキーボード操作です。車窓を見たいときは **D** で自動運転に切り替え、**V** で視点を変えられます。

| キー | 操作 |
| --- | --- |
| ↑ / ↓ | マスコンを一段ずつ操作 |
| W / S | 力行 / ブレーキ |
| D | 手動運転と自動運転の切り替え |
| V / C | 視点の切り替え / 車外・客室から運転台に戻る |
| Space | 押している間、警笛を鳴らす |
| F1 / M | 運転時刻表 / 広域路線図 |
| Esc | ポーズメニューを開く |

## 収録範囲と制約

- RC3の路線データは107経路、323列車です。上下や運転区間の違いを別経路として数えています。実在の路線をもとにした独自の運転設定を含みます。
- 駅の配線、勾配、建物、車両の細部には推定があります。全区間の連続走行と現地映像の照合は完了していません。実際の運行案内には利用できません。
- 一部の列車IDが旧版から変わりました。以前のセーブデータからの再開は未確認です。更新後はダイヤを選び直してください。

## 開発資料

RC3は **Unreal Engine 4.27.2 / C++** で開発しています。`main` にはプロジェクト案内と初期設計資料を置いています。配布版と同じコードを確認するには、次のリンクからRC3のソースを開いてください。

- [RC3 配布版のソース一式](https://github.com/wingzone94/OpenTrainSimulator/tree/6ddc98fbf0469705dd56e0dabe7b67a6b05a8318) · [開発ブランチ](https://github.com/wingzone94/OpenTrainSimulator/tree/ue427/rc3-scenery-20261231)
- [小田急3000形のモデル構成と書き出し手順](https://github.com/wingzone94/OpenTrainSimulator/blob/6ddc98fbf0469705dd56e0dabe7b67a6b05a8318/Tools/Odakyu3000/README.md)
- 初期設計資料　[基本構成](docs/ARCHITECTURE.md) · [データ仕様](docs/DATA_SCHEMA.md) · [試験計画](docs/TEST_PLAN.md) · [設計判断](docs/DECISIONS.md)

## 素材と利用範囲

個人での試用を想定した非公式のシミュレーターです。素材には外部公開の審査が完了していないものがあります。再利用・再配布を検討する場合は、[RC3の素材台帳](https://github.com/wingzone94/OpenTrainSimulator/blob/6ddc98fbf0469705dd56e0dabe7b67a6b05a8318/docs/asset_ledger.csv)、ゲーム内クレジット、各素材の利用条件をご確認ください。
