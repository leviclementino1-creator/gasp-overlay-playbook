# 09 · Build & machine traps

| Symptom | Cause | Fix |
|---|---|---|
| "Unable to build while Live Coding is active" building a project whose editor is *not* open | another project's editor of the same engine is open (UBT checks the shared editor executable) | `Build.bat ... -NoHotReloadFromIDE` |
| Opening the `.uproject` silently copies the whole project | `"EngineAssociation": "5.8"` and the version selector decided to make a duplicate | pin the engine's **GUID** in `EngineAssociation` (from the registry / Launcher install) |
| `.bat` files fail with paths with spaces from Git Bash | bash quoting | run engine batch files from PowerShell with `&` |
| Never call `UnrealBuildTool.exe` directly | wrong environment, wrong .NET | `Engine\Build\BatchFiles\Build.bat <Target> Win64 Development -Project=... -WaitMutex` |
| Link error LNK1104 on the game DLL right after a test crashed | `CrashReportClientEditor.exe` still holds the DLL | stop that process, build again |
| The engine hangs at start-up with 2–5 s of CPU used | the Zen storage server it started shut itself down a second later ("sponsor processes are all gone") | start `zenserver.exe` by hand with the same data dir and port and leave it running; commandlets that need no picture can take `-nullrhi` |
| Frame-time measurements look wrong | a remote-desktop virtual display adapter (Parsec etc.) | never measure over remote desktop |
| Tests fail at random while you render a video | the game drops to a few frames a second; hit windows are traced on one frame | look for "longest step" in the log before believing a failure; use fixed-step films |
| A crash mid-run loses a day of work | — | commit before long test runs |

## The commands

```powershell
# compile (editor closed for THIS project)
& "C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" MyGameEditor Win64 Development -Project="C:\MyGame\MyGame.uproject" -WaitMutex

# a Python setup script, no editor window
& tools\run_python.ps1 -Project C:\MyGame\MyGame.uproject -Script Scripts\setup.py

# a film, off screen, fixed step
& tools\film.ps1 -Project C:\MyGame\MyGame.uproject -Map /Game/Maps/Arena -Commands "Playbook.Move 1 0 3, Playbook.Film 4 walk" -Name walk

# two players on one PC: a listen server and a client
UnrealEditor.exe MyGame.uproject /Game/Maps/Arena?listen -game
UnrealEditor.exe MyGame.uproject 127.0.0.1 -game
```

## Source control

- Marketplace / Fab packs stay **out of git** (`.gitignore` their folders); commit only your code, scripts and your own
  content folder. Scripts that rebuild assets from the packs are what make that possible.
- Commit checkpoints often, and tag versions someone approved (`carry-arm-approved`): "go back to the version I
  liked" is then one command.
