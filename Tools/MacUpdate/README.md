# Intel Mac の GitHub 更新

RC4 以降の出発画面で「更新」または U を選ぶと、同梱の OTUpdate が公開リリース一覧を取得する。自動チェックやセーブの送信はしない。最新100件のうち公開済みの `vX.Y.Z-rc.N` または `vX.Y.Z` を数値順に比較する。同じ番号では正式版を優先する。対象の Intel Mac 版が未掲載のときは更新を中止する。

GitHub API のアセット名・サイズ・SHA-256 とリポジトリ・タグを含むメッセージを Ed25519 で検証する。ダウンロードした圧縮ファイルを検証後、専用フォルダに展開する。アプリの署名、タグ、Pak、更新ツールを確認する。Apple の Developer ID 署名や公証は別途必要な工程で、本版はアドホック署名を使用している。

標準のインストール先は `/Applications/OpenTrain Simulator.app`。ゲーム終了後に利用者が入れ替えを選択すると、同一ボリューム上で新旧のフォルダを交換する。旧版はダウンロードに残す。権限不足や別ボリュームの場合は保存先から手動で更新する。更新後のアプリを自動起動しない。

## 配布用の作成

1. `Config/DefaultGame.ini`、出発画面、App.swift の current、テスト用タグと Info.plist の OTReleaseTag を同じ版に合わせる。OTUpdate は macOS 12 以降。UE4.27.2 の Mac Shipping を新規にビルド・Cook・Stage する。
2. 下記のコマンドで同梱用と試験用を作る。テストの最後は公開一覧を読むのでネット接続が必要。
3. `OpenTrain Simulator Mac/OpenTrain Simulator.app/Contents/Helpers/OTUpdate` を作成してから、ヘルパーとアプリをこの順で署名する。展開時に UE4 の空の Binaries/Mac ディレクトリを残す。OTM 5点を忘れない。macOSのtar展開で濁点が分解されるため、署名対象内のクレジットと説明書は英数字名で保持する。
4. 公開鍵に対応する秘密鍵をローカルで指定する。秘密鍵をソースや配布物に含めない。鍵の変更時は旧鍵で新しい公開鍵を含む移行版を署名する。署名には OpenSSL 3以降、配布ファイル作成には xz が必要。展開はmacOS標準のtarを使い、外部コマンドには依存しない。
5. 署名済みの配布物を試験用ツールで展開し、起動を確認する。リリースには tar.xz、Mac-x86_64.sig、SHA256SUMS.txt の3ファイルを添付する。

```bash
set -euo pipefail
export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer
src=Tools/MacUpdate
xcrun swiftc -j 1 -target x86_64-apple-macosx12.0 "$src"/{Update,App}.swift -o "$out/OTUpdate"
xcrun swiftc -j 1 -target x86_64-apple-macosx12.0 -DTESTING "$src"/{Update,App,Test}.swift -o "$out/TestUpdate"
"$out/TestUpdate"
# 配置・署名後、pkg は新規の配布フォルダの絶対パス
tag=v0.9.0-rc.4
name="OpenTrainSimulator-$tag-Mac-x86_64.tar.xz"
(cd "$pkg" && COPYFILE_DISABLE=1 /usr/bin/tar -cf - "OpenTrain Simulator Mac" | xz -T1 -1 -c > "$name")
bash "$src/sign.sh" "$tag" "$key" "$pkg"
mkdir "$out/trial"
"$out/TestUpdate" "$pkg/$name" "$(cut -d' ' -f1 "$pkg/SHA256SUMS.txt")" "$out/trial"
```
