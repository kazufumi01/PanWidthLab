# Mix Study Note 065 Pan & Width — by Johan Plus Kei

**無料配布中 / Free.** VST3 / AU / Standalone（Mac: Apple Silicon / Intel）

パン・広がり（M/S）・Haas・極性・モノ互換を、お手本を聴いて再現するミッションで練習するプラグインです。ゴニオメーターと相関メーターで「いま聴いている音」を見ながら耳で合わせ、［判定する］で採点します。
Practise pan, stereo width (M/S), Haas delay, polarity and mono compatibility by matching a reference by ear, with a goniometer and correlation meter. Press **Judge** to get scored.

[![MSN065 Pan & Width](docs/after_0.1.4_m21_judge_reveal.png)](https://github.com/kazufumi01/PanWidthLab/releases/latest)

2-1 狭くなった音を元の広さへ（判定後）/ Restore a narrowed image, judged

- 対応する Study Note / Study notes: 初級 3 バランス・中級 8 ステレオと位相 / Basic 3 & Intermediate 8
- 使い方：ミッションを選び、［お手本］［課題］を聴き比べて道具で直し、［判定する］。［答え合わせ］で隠れていた問題が分かります。［◀ 戻る］［次へ ▶］でレッスンを移動。
  Pick a mission, compare Reference and Problem, fix it, press **Judge**. **Reveal** shows the hidden problem. **◀ Prev / Next ▶** move between lessons.
- ダウンロード / Download: [Releases](https://github.com/kazufumi01/PanWidthLab/releases/latest)（zip の中の HOW_TO_INSTALL.txt を参照 / see HOW_TO_INSTALL.txt in the zip）
- 未公証のため、初回はターミナルで検疫フラグを外す必要があります / Not notarized: a one-time quarantine removal is needed.
- Windows 版は未提供・未検証です / No Windows build yet (untested).

Mix Study Note シリーズは、番号順に立ち上げていくと卓の信号の流れどおりに MIX が進むように並べています（… → 060 Balance → 065 Pan & Width → 070 Reverb → …）。
The Mix Study Note numbers follow the console signal flow, so opening them in order walks you through a mix.

- 学習ノート / Study notes: https://kazufumi01.github.io/
- 日本語での解説はブログで → [jpk.seesaa.net](https://jpk.seesaa.net/) / Japanese tutorials on my blog: [jpk.seesaa.net](https://jpk.seesaa.net/)

© 2026 Johan Plus Kei. 無料で使えますが、無断の再配布・販売はできません（同梱の license.txt）。
Free to use; please do not redistribute or sell (see license.txt). Uses JUCE and the VST3 SDK; VST is a trademark of Steinberg Media Technologies GmbH.

---

## 開発メモ / Development
- ビルド：`./build.sh`（`--native` で手元のアーキテクチャのみ、`--no-copy` でプラグインフォルダへコピーしない）
- テスト：`test/run.sh`
- 配布 zip：`packaging/mac/build_zip.sh PanWidthLab "MSN065 Pan and Width" MSN065-PanWidth <ver>`
- 仕様は SPEC.md、経緯は DECISIONS.md、現在地は HANDOFF.md
- 共通コード：ThirdParty/jpk-lab-core（jpk-lab-core/tools/vendor.sh で同期。ここでは編集しない）
