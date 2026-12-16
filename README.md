# Mix Study Note 065 Pan & Width — by Johan Plus Kei

**無料配布中 / Free.** VST3 / AU / Standalone（Mac: Apple Silicon / Intel）

パン・広がり（M/S）・Haas・極性・モノ互換を、お手本を聴いて再現するミッションで練習するプラグインです。ゴニオメーターと相関メーターで「いま聴いている音」を見ながら耳で合わせ、［判定する］で採点します。
Practise pan, stereo width (M/S), Haas delay, polarity and mono compatibility by matching a reference by ear, with a goniometer and correlation meter. Press **Judge** to get scored.

[![MSN065 Pan & Width](docs/after_0.1.4_m21_judge_reveal.png)](https://github.com/kazufumi01/PanWidthLab/releases/latest)

2-1 狭くなった音を元の広さへ（判定後）/ Restore a narrowed image, judged

- 対応する Study Note / Study notes: 初級 3 バランス・中級 8 ステレオと位相 / Basic 3 & Intermediate 8
- 使い方：ミッションを選び、［お手本］［課題］を聴き比べて道具で直し、［判定する］。［答え合わせ］で隠れていた問題が分かります。［◀ 戻る］［次へ ▶］でレッスンを移動。
  Pick a mission, compare Reference and Problem, fix it, press **Judge**. **Reveal** shows the hidden problem. **◀ Prev / Next ▶** move between lessons.
- **自分の曲 / My Mix**（0.1.5〜、DAW の既定）：自分のトラックに挿して Pan・Width・L/R ディレイ・極性をそのまま使えます。相関・モノ化時の低下・左右バランスを目安ランプ（点数なし）で知らせます。［練習］に切り替えるとミッションに戻ります。
  **My Mix** (0.1.5+, default in a DAW): use Pan, Width, L/R delay and polarity on your own track, with guide lights for correlation, mono drop and balance (no score). Switch to **Lessons** for the missions.
- ダウンロード / Download: [Releases](https://github.com/kazufumi01/PanWidthLab/releases/latest)
  - Mac（macOS 11+、AU / VST3 / Standalone）：`*-mac.pkg` インストーラー、または `*-mac.zip`（手動。zip 内の HOW_TO_INSTALL.txt を参照）
    Mac: `*-mac.pkg` installer, or `*-mac.zip` for manual install (see HOW_TO_INSTALL.txt).
  - Windows（10 / 11 64bit、VST3 / Standalone）：`*-win64.exe` インストーラー、または `*-win64.zip`（手動）
    Windows: `*-win64.exe` installer, or `*-win64.zip` for manual install.
- Mac 版は未公証です。pkg を開いて止められたら「システム設定 › プライバシーとセキュリティ」の「このまま開く」を押してください（macOS 14 以前は pkg を右クリック › 開く）。zip 版は初回にターミナルで検疫フラグを外します。
  Mac builds are not notarized: if the pkg is blocked, click **Open Anyway** in System Settings › Privacy & Security (macOS 14 or earlier: right-click the pkg › Open).
- **Windows 版は実機で動作未検証です**（自動ビルド、コード署名なし。「PC が保護されました」→「詳細情報」→「実行」）。不具合は Issues へ。
  **The Windows build is untested on real hardware** (automated build, not code-signed). Please report problems via Issues.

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
- インストーラー（Mac）：`packaging/mac/build_pkg.sh PanWidthLab "MSN065 Pan and Width" MSN065-PanWidth <ver> com.jpk.panwidthlab`
- Windows：Actions の「Build Windows」を手動実行（release_tag に `v<ver>` で Release に添付）
- 仕様は SPEC.md、経緯は DECISIONS.md、現在地は HANDOFF.md
- 共通コード：ThirdParty/jpk-lab-core（jpk-lab-core/tools/vendor.sh で同期。ここでは編集しない）
