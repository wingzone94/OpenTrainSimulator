# 車内放送の利用記録

**VOICEVOX:玄野武宏**（ノーマル、スタイル11）

2026年12月19日に確認。個人利用限定の日本語音声。乗務員の録音や音声模倣は使わない。初期状態では消音し、運転中に U で切り替える。H の案内にもクレジットを表示する。

| 対象 | 確認先と扱い |
|---|---|
| 合成用のプログラム | [VOICEVOX ENGINE](https://github.com/VOICEVOX/voicevox_engine) の公式macOS x64配布版 [0.26.2](https://github.com/VOICEVOX/voicevox_engine/releases/tag/0.26.2) をオフライン作成に使用。配布版の engine_manifest_assets/terms_of_service.md と[ソフトウェア利用規約](https://voicevox.hiroshiba.jp/term/)を確認。原著者のコード、実行ファイル、辞書、ライブラリはゲームと配布用データに含めない。 |
| 音声モデル | [VOICEVOX 音声モデル利用規約](https://github.com/VOICEVOX/voicevox_vvm/blob/main/TERMS.txt) および配布版の話者別規約を確認。モデルは合成時だけ使用し、同梱、転用、音声モデルの学習は行わない。 |
| 生成した文 | [VirVox Projectの音声利用条件](https://virvoxproject.wixsite.com/official/voicevox%E3%81%AE%E5%88%A9%E7%94%A8%E8%A6%8F%E7%B4%84) と配布版の c30dc15a-0992-4f8d-8bb8-ad3b314e6a6f/policy.md に従い、上記表記を使用。個人の非公開ビルドと比較試聴用の音声に限定。第三者への利用許諾や公開判定は行っていない。 |

## 作成工程

station_readings.csv を読み辞書、announcements.csv を発駅と次の停車駅ごとの原稿として使う。Tools/Revision2/announcements.py はローカルのエンジンで、一文ずつステレオ44.1 kHz、16 bit PCMに合成する。走行中は通信も合成もしない。発車前から該当する一文を非同期で読み、発車後12 mを超えた時に一度だけ再生する。70 m以後の遅着、区間の変更、中途再開、消音中の発車は読み飛ばす。

西大井は標準、アクセント核3、核4と、核3で「に」を少し長くする案を聴き比べた。採用した試作は速度0.945、ポーズ0.235秒。走行音のテスト素材を合わせた比較では、発話時に機械音を約3分の1に抑えた案が聞き分けやすかった。これは合成した試聴用ミックスで、実車のアクセント確認、走行中の実機音量、実際の車内明瞭度は別に検証する。
