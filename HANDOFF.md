- 2026-12-19 追記：仕様ズレ二巡目。v0.1.8（+0.0.1 済）。MISSION を番号付き手順リストに。ダイヤル: PAN/WIDTH 大・L/R DELAY 小（パート別 PAN は中）。11px 未満解消。状態：テスト・ShotTest fails=0。Mac ネイティブでビルド・auval 合格（Pwl1）・導入済み。共通部品は jpk-lab-core 0.1.19（JpkFlat.h: StepList / splitSteps / boldTerms、ArcKnob::setDialSize）。Windows 未確認。
# HANDOFF — 作業の現在地（Pan & Width Lab）

## 現在地（手動/AI更新欄）
- 2026-12-21 23:45 追記（Antigravity）：0.1.13 の Mac Universal ビルド・auval(Pwl1)合格・test/run.sh fails=0・dist に pkg/zip 作成済み。残り：ユーザー確認後に commit・push・Release v0.1.13（gh 未導入）・Windows Actions 実行。
- 2026-12-21 追記：0.1.13。ゴニオの拡大を「毎フレームのピークに合わせる」から固定スケール（-6 dBFS で外周）に変更（ユーザー指摘「レベルに過度に大きく反応」）。このMacに導入済み。ユーザー確認前で未 commit・未公開。
- 2026-12-21 追記：0.1.12。ゴニオ画面が黒い原因は、ui::k* 色定数が jpk::flat::col（inline 変数）の値コピーで、配布ビルド（LTO）では 0（透明の黒）に固定されていたこと（0.1.7〜0.1.11）。参照に変更して解決。テストビルドでは再現しない。
- 2026-12-21 追記：0.1.11（+0.0.1 済）。ゴニオメーターを見やすく（線で結ぶ・残像・信号なし表示・停止時は消える）。DSP・パラメーター変更なし。test/run.sh fails=0、auval 合格。ユーザー承認で commit・push・Release v0.1.11。Windows 実機は未確認。
- 2026-12-20 追記：0.1.10（+0.0.1 済）。Windows(MSVC C4576)ビルド失敗の修正：PluginEditor.cpp のミッションコード表示行の複合リテラルを static 配列 kLv に置換（挙動不変）。ビルド・auval 合格・導入済み、test/run.sh fails=0、Mac pkg/zip（Universal）作成済み。Windows Actions と DAW 実機は未確認。
- 2026-12-20 追記：0.1.9（+0.0.1 済）。JpkFlat.h の boldTerms のヒープ破壊（範囲外書き込み）を修正（jpk-lab-core 0.1.22 と同じ最小パッチ。JpkFlat.h の他の差分は未同期）。ビルド・auval（Pwl1）合格・導入済み、test/run.sh fails=0。DAW 実機は未確認。
- 2026-12-18 追記（0.1.7）：Flat Instrument デザインへ全面刷新（DSP・パラメータID は変更なし。+0.0.1 済）。3カラム化、SOURCE（DEMO/TRACK/SAMPLE＋AUTO）追加、ステレオ場・ノブ・READOUT・JUDGE をフラット化。
- ビルド・確認（0.1.7）：build.sh（universal）成功、auval 合格、test/run.sh（ShotTest）fails=0。AUTO の実機動作（エディタを開いている間のみ切替）・DAW 実機・Windows は未確認。
- 2026-12-18 追記（v0.1.6）：Mac（Intel）へ導入済み・auval 合格。DAW 実機での聴き比べ・Windows は未確認。
- 2026-12-18 追記（v0.1.6・mymix）：Demo 配置を平均 −18／ピーク −6 dBFS 以内に（Arrangement::prepare、core DemoLevel.h）。test/run.sh fails=0。実測：ピーク +0.4 → −6.0／RMS −22.6。auval・DAW 実機・インストールは未実施。
- 2026-12-16 追記（ユーザー申告）：DAW 実機確認済み（「自分の曲」モード含む）。Windows は実機未検証のまま公開（README・リリース本文・サイトに未検証と明記済み）。下の「DAW 実機は未確認」等の記述は古い。
- 2026-12-16 記録整合（読み取り確認：git log/Releases）：MSN065 Pan & Width 0.1.5 は main/mymix（93b7dfb）にコミット・push 済み、GitHub Release v0.1.5（Mac pkg/zip・Windows exe/zip）公開済み。残り：Windows 実機確認、0.1.5 の My Mix 実機確認。
- 2026-12-16 追記（0.1.5・mymix ブランチ）：「自分の曲」モードを追加（jpk-lab-core 0.1.4 の MyMix.h。仕様は SPEC.md 末尾）。ビルド（--native --no-copy）成功、test/run.sh 全件合格（My Mix 9件追加：素通しビット一致・往復・保存復元・ガイド）。画面：docs/after_0.1.5_mymix.png。auval・DAW 実機は未確認。ガイドの閾値は仮。
- 2026-12-16 追記（0.1.4）：「答え合わせ」ボタンをヘッダーから判定窓の［判定する］の右横へ移動（判定窓幅330pxを半分ずつ。「点数を常に表示」時も同じ位置）。画面：`docs/after_0.1.4_*.png`
- 2026-12-16 追記（0.1.3）：レッスン選択欄の左に「◀ 戻る / ◀ Prev」ボタンを追加（先頭では無効。Cleanup と同じ位置・幅）。DAW表示名を `MSN065 Pan&Width`（PLUGIN_NAME。バンドル名は `MSN065 Pan and Width`）、UI タイトルを `Mix Study Note 065 Pan & Width` に変更（信号の流れ優先で Balance・Pan を後ろへ。当初 010 → 065）（PLUGIN_CODE・BUNDLE_ID は不変）。画面：`docs/after_0.1.3_m21_prev_button.png`。DAW 実機は未確認
- 最終更新：2026-12-15（Antigravity：DAW実機確認完了を記録）
- バージョン：0.1.2（ゴニオL/R修正、1-2ソロ・参照メモ行、課題パン幅拡大、Judgeモード等）／jpk-lab-core 0.1.3
- ビルド：Mac（Intel、`./build.sh --native`）成功・auval 合格・プラグインフォルダに導入済み（旧 0.1.0 はゴミ箱へ）。universal は未実施
- 自動テスト：`test/run.sh` 30件合格（7ミッション×4課題で「正解で合格・未操作で不合格」、起動時は無音、課題切替で道具が初期値）。テストは共有設定ファイルの進捗を書き換えない（実行前後で保存・復元）
- 2026-12-13：テストで書き込まれていた PanWidthLab.passed／.hints を共有設定ファイルから削除（旧値 passed=1-1,1-2,2-1,2-2,3-1,3-2,9-1／hints=3-1:1）
- 画面：docs/before_0.1.0_*.png（変更前）、docs/after_0.1.1_*.png（変更後）
- 実機（耳での確認）：DAW実機確認完了（2026-12-15）。Windows：実機未検証
- 次にやること：
  1. LabLookAndFeel と描画ヘルパー（パネル・ピル・見出し）を jpk-lab-core へ移す（Cleanup と2重になっている）
  2. 必要に応じて 9-1 自由練習の基準・許容値の微調整
  3. 正式な製品名の決定、Universal ビルド・配布準備
- 注意：monoChk は読み込み時に必ずオフ。採点窓 3 秒

## 作業ログ（自動スナップショット・直近3件保持）
<!-- AUTO-SNAPSHOT-START -->
### スナップショット 2026-12-15 19:25
- CMake VERSION: `0.1.2`
- ブランチ: `main`
- 未コミット変更:
  - `?? .claude/`
  - `?? .github/`
  - `?? CLAUDE.md`
  - `?? handoff-in.prompt.md`
- 直近コミット（5件）:
  - ceb838c 12-13 23:29 0.1.2: goniometer L/R fix, 1-2 solo and reference memo row, wider problem pans, Judge (game) mode with optional live score
  - 932e102 12-13 22:28 Pan & Width Lab 0.1.1: Lab series UI, 8-part demo arrangement, panning-basics 1-2, play/stop with fades, tools reset per problem, L/R channel delays
  - 5c10a5f 12-13 16:59 Pan & Width Lab 0.1.0: prototype (missions 1-1..9-1, result scoring, jpk-lab-core 0.1.3)
<!-- AUTO-SNAPSHOT-END -->
