# Extensions

These aren't part of the published mod. `build.py` adds them on request and
writes the paths into the generated file, so rebuild the mod after moving a
program.

| Option | Adds |
| --- | --- |
| `--limited EXE` | Changes of two locations that need administrator rights: the image options of `DefenderAgentScan.exe` and the task folder `RemoteApp and Desktop Connections Update` |
| `--task-select EXE` | Selects the task or key after the UAC prompt, on administrator accounts |
| `--rainmeter EXE --rainmeter-ini INI --rainmeter-config NAME` | Sends the counters and the five latest changes to a Rainmeter skin |
| `--wbemtest` | Operates WMI Tester up to the list of instances |

```
python build.py --task-select "D:\Tools\startup-change-select.exe" -o monitor.wh.cpp
```

## limited

```
cargo build --release --locked --manifest-path extensions/limited/Cargo.toml
```

Set `WINDHAWK_EXE` when building if Windhawk isn't in `C:\Program Files\Windhawk`.
Start the program as administrator after the mod, for example with a scheduled
task. It exits when the mod stops. Keep it in a folder that only administrators
can write to.

## task-select

Run `extensions/task-select/Build.ps1 -OutDir <folder>` in a Visual Studio x64
developer shell, and copy the program to its final location before running
`build.py`. The mod only starts the program if its SHA-256 matches.

## rainmeter

The skin receives these variables: `Added`, `Edited`, `Removed`, `Login`,
`Tasks`, `Services`, `Extensions`, `Limited`, `Rows`, and for each of the five
rows `LogTime1`, `LogAct1`, `LogName1`, `LogSrc1` and so on. It can ask for them
again by sending message `32839` (`WM_APP + 71`) to the window class
`StartupChangeMonitor`; `32840` opens the history.
