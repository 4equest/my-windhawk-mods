# My Windhawk mods

[English](README.md)

[Windhawk](https://windhawk.net/) 用の mod です。

![標準のポインターに表示した IME の入力モード](images/ime-mode-cursor/pointers.png)

| mod | |
|---|---|
| [ime-mode-cursor](mods/ime-mode-cursor.wh.cpp) | 日本語入力のモードを、文字選択ポインターの横に表示します |
| [startup-change-monitor](mods/startup-change-monitor.wh.cpp) | 自動実行される項目が追加、変更されたときに通知します |
| [dark-property-sheets](mods/dark-property-sheets.wh.cpp) | 暗いカスタムテーマで、従来のプロパティ画面の表示を直します |
| [session-system-colors](mods/session-system-colors.wh.cpp) | 従来のシステムカラー6色を、サインイン中だけ変更します |
| [excel-light-sheet](mods/excel-light-sheet.wh.cpp) | カスタムテーマで配色を暗くしても、Excel のシートを明るく保ちます |
| [vscode-grab-cursors](mods/vscode-grab-cursors.wh.cpp) | VS Code でドラッグ中に表示される手のカーソルを置き換えます |
| [startallback-taskbar-gaps](mods/startallback-taskbar-gaps.wh.cpp) | 分割した StartAllBack のタスクバーで、隙間の背後をクリックできるようにします |

各 mod の設定と説明は、英語と日本語に対応しています。

### ime-mode-cursor

![入力モードの切り替え](images/ime-mode-cursor/modes.gif)

### startup-change-monitor

![変更の履歴](images/startup-change-monitor/history-ja.gif)

### dark-property-sheets

左が mod なし、右が mod ありです。

![mod の有無によるプロパティ画面の違い](images/dark-property-sheets/before-after.png)

## 導入

Windhawk 1.7.3 以降が必要です。`mods` のファイルを開いて内容をコピーし、Windhawk の
「新規 Mod を作成」で開いたエディターの内容と置き換えてコンパイルします。

## ビルドとテスト

`build.ps1` には PowerShell 7.3 以降が必要です。Windhawk に付属するコンパイラーを使います。結果は `out` に入ります。

```powershell
.\build.ps1 -Test
.\build.ps1 -Mod ime-mode-cursor -Architecture x64 -Test
```

`startup-change-monitor` は
[src/startup-change-monitor](src/startup-change-monitor) のファイルから組み立てます。

## ライセンス

[MIT](LICENSE)
