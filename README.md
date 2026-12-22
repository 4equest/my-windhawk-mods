# My Windhawk mods

[日本語](README.ja.md)

Mods for [Windhawk](https://windhawk.net/).

![IME mode badges on the standard pointers](images/ime-mode-cursor/pointers.png)

| Mod | |
|---|---|
| [ime-mode-cursor](mods/ime-mode-cursor.wh.cpp) | Shows the Japanese input mode as a badge next to the text pointer |
| [startup-change-monitor](mods/startup-change-monitor.wh.cpp) | Notifies you when a program adds or changes something that starts automatically |
| [dark-property-sheets](mods/dark-property-sheets.wh.cpp) | Fixes classic property dialogs when a dark custom theme is used |
| [session-system-colors](mods/session-system-colors.wh.cpp) | Overrides six classic system colors for the current session |
| [excel-light-sheet](mods/excel-light-sheet.wh.cpp) | Keeps Excel sheets light when a custom theme uses dark system colors |
| [vscode-grab-cursors](mods/vscode-grab-cursors.wh.cpp) | Replaces the hand cursors which VS Code draws while dragging |
| [startallback-taskbar-gaps](mods/startallback-taskbar-gaps.wh.cpp) | Makes the gaps of a segmented StartAllBack taskbar click-through |

The settings and the descriptions of the mods are in English and Japanese.

### ime-mode-cursor

![Switching the input mode](images/ime-mode-cursor/modes.gif)

### startup-change-monitor

![History of changes](images/startup-change-monitor/history-en.gif)

### dark-property-sheets

Without the mod on the left, with it on the right.

![Property dialog without and with the mod](images/dark-property-sheets/before-after.png)

## Installation

Windhawk 1.7.3 or later. Open a file in `mods`, copy its content, choose
"Create a New Mod" in Windhawk, replace the text in the editor and compile it.

## Build and test

`build.ps1` needs PowerShell 7.3 or later and uses the compiler that comes with Windhawk. The results are in `out`.

```powershell
.\build.ps1 -Test
.\build.ps1 -Mod ime-mode-cursor -Architecture x64 -Test
```

`startup-change-monitor` is assembled from the files in
[src/startup-change-monitor](src/startup-change-monitor).

## License

[MIT](LICENSE)
