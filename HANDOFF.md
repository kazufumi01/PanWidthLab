# HANDOFF — 作業の現在地（Pan & Width Lab）

## 現在地（手動/AI更新欄）
- 最終更新：2026-12-13（Claude）
- バージョン（CMakeLists.txt）：0.1.0（新規）／jpk-lab-core 0.1.3（b6aa4dd）
- ビルド：Mac（Intel、このMacのアーキテクチャのみ `./build.sh --native`）で成功。auval 合格。universal ビルドは未実施
- 自動テスト：`test/run.sh` で 7ミッション×4課題＝28件、「正解の設定で合格・未操作で不合格」をすべて確認。画面は test/shots/*.png
- 実機（DAW で耳での確認）：未確認。Windows：未確認
- 済んだこと：SPEC.md（画面・ミッション・採点式・DSP式）、jpk-lab-core に StereoMeter／LabMission、試作プラグイン
- 次にやること：
  1. DAW（Ableton）で耳での確認：Haas・逆相・幅の差が素材で聞き分けられるか、許容値（初級×2.5／中級×1.6）が妥当か
  2. デモ素材の広がりが狭い（幅 S/M ≈ −11.5 dB）。素材フォルダの実ステムで 2章を試す
  3. 9-1 自由練習の採点を、課題の種類に合わせた基準に（今は解決した種類の基準で採点）
  4. UI の最終デザイン（GPT 担当）に渡す：UI_HANDOFF.md を作る
  5. 製品名の決定
- 注意：monoChk は読み込み時に必ずオフ（バウンス事故防止）。採点窓は 3 秒なので、操作後は数秒で点が安定する
