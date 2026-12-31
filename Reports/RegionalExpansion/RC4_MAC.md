# RC4　Intel Mac 配布物の識別

v0.9.0-rc.4、ビルド0.9.8。UE4.27.2 Shipping、x86_64。アプリはアドホック署名で公証なし。macOSの保護設定は変更していない。Ed25519は更新パッケージ用の署名。配布物のソースと梱包手順は 04df9311512141b06d5f1c80132a744290b85d66。比較時点のインストール済みアプリはRC3 0.9.7。

|対象|SHA-256|
|---|---|
|RC4 実行ファイル|`2d36003e513cbc23857048743e87bc1be9aa72ecf171e0688acb76a52d8eb7f0`|
|RC4 Pak|`011b1b7e3b6b22f3ada4fae5bca1a7f9a3def38852c3a42fd1cdcbacdb21f3a1`|
|RC3 実行ファイル|`6604eb09168322d3fd56758d2a9bad9a8151cc883b13c913595617d361a9d39e`|
|RC3 Pak|`2266791daf8293a37b47a2f0619b3c75625937abbd17f433ea7f8a291a902ac2`|
|RC4 tar.xz|`c9be16009b78a18a1e8186c1249ea7e709e626eb8114ca8d377e4fa0b2225d5f`|

試験の成否は [試験記録](TEST_RESULTS.md)、容量は [性能記録](PERFORMANCE_REPORT.md)、メニュー照合結果は [列車別表](MAC_RC4_MENU.csv) を参照。撮影した試走や動画の時間は描画性能値に転用しない。

## 正式公開

2027年1月1日（日本時間）、[GitHubの同一リリース](https://github.com/wingzone94/OpenTrainSimulator/releases/tag/v0.9.0-rc.4)をプレリリースから正式版に変更。タグは `v0.9.0-rc.4`、対象は `7aa78fa27ceb9eff7a0fa7c5f1d0848d014951f3`。更新署名にはタグとファイル名を含めている。公開済みのアプリ、添付3件、署名とタグを維持し、インストール済みの同じRC4には再更新を要求しない。タグ以降の検査と文書の変更は配布物に含めていない。配布区分の変更による路線・車両の合否変更はない。
