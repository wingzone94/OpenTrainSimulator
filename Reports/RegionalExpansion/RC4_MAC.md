# RC4　Intel Mac 配布物の識別

v0.9.0-rc.4、ビルド0.9.8。UE4.27.2 Shipping、x86_64。アプリはアドホック署名で公証なし。macOSの保護設定は変更していない。Ed25519は更新パッケージ用の署名。誉田更新版のゲームコードは ae88515de0b36833a9137084853e367f23b0c5fb、同梱の「はじめに.md」を含むソースは 142df752fc9fab302d1818a030b3cc27af462dbf。比較対象はRC3更新版7。

|対象|SHA-256|
|---|---|
|RC4 実行ファイル|`2da3ab49ebfb995c47477452a7c442b8f28b23dd135b93d1aa524d7436a50789`|
|RC4 Pak|`011b1b7e3b6b22f3ada4fae5bca1a7f9a3def38852c3a42fd1cdcbacdb21f3a1`|
|RC3 実行ファイル|`6604eb09168322d3fd56758d2a9bad9a8151cc883b13c913595617d361a9d39e`|
|RC3 Pak|`2266791daf8293a37b47a2f0619b3c75625937abbd17f433ea7f8a291a902ac2`|
|RC4 tar.xz|`e7cd7c67f0cdda383a8771b3936964e38a52bb9de942600a4c4c853341238e8e`|

試験の成否は [試験記録](TEST_RESULTS.md)、容量は [性能記録](PERFORMANCE_REPORT.md)、メニュー照合結果は [列車別表](MAC_RC4_MENU.csv) を参照。撮影した試走や動画の時間は描画性能値に転用しない。

## 初回の正式公開

2027年1月1日（日本時間）、[GitHubの同一リリース](https://github.com/wingzone94/OpenTrainSimulator/releases/tag/v0.9.0-rc.4)をプレリリースから正式版に変更。タグは `v0.9.0-rc.4`、対象は `7aa78fa27ceb9eff7a0fa7c5f1d0848d014951f3`。更新署名にはタグとファイル名を含めている。公開済みのアプリ、添付3件、署名とタグを維持し、インストール済みの同じRC4には再更新を要求しない。タグ以降の検査と文書の変更は配布物に含めていない。配布区分の変更による路線・車両の合否変更はない。


## 誉田更新版

初回公開時と同じリリース・ビルド番号で配布アーカイブ、更新用署名、SHA256SUMS.txt を差し替え。実行ファイルと説明書を更新し、車両・景観のPakは初回RC4と同一。タグの自動ソースは初回の状態なので、更新版は [142df75](https://github.com/wingzone94/OpenTrainSimulator/tree/142df752fc9fab302d1818a030b3cc27af462dbf) を使用する。同一タグを更新チェックで検出しないため、旧RC4利用者は手動で入れ替える。新規運転で京葉線の列車323〜326を選択する。運行時刻は [誉田の試走記録](REVIEW_KEIYO.md) を参照。
