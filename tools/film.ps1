# Films the game off screen at a fixed 30 frames a second and joins the frames into an mp4.
#   & tools\film.ps1 -Project C:\MyGame\MyGame.uproject -Map /Game/Maps/Arena -Commands "Playbook.Move 1 0 3, Playbook.Film 4 walk" [-Name walk] [-Extra "-PlaybookBones=pelvis,hand_r"]
#
# Why each switch:
#   -game -RenderOffScreen  a real game with real rendering and no window: you keep using the PC. (In a window the
#                           engine can assert taking a screenshot when the window is covered or minimised.)
#   -benchmark -fps=30      a FIXED step: every frame is exactly 1/30 s of game time however slow the PC is, so a film
#                           is exact and the per-frame notes of two runs compare line by line. Real-time tests are
#                           worthless while you play or render something else; fixed-step films are not.
#   -WindowStyle Hidden     no console window popping up (and no -log: it opens one).
# Needs ffmpeg on the PATH. The frames are deleted once the mp4 exists. Notes: Saved/Film/<name>.txt.
# Call it with & (a value that begins with a dash is lost through "powershell -File").
param([Parameter(Mandatory = $true)][string]$Project, [string]$Map = "", [Parameter(Mandatory = $true)][string]$Commands,
      [string]$Name = "film", [string]$Extra = "", [int]$Width = 1280, [int]$Height = 720,
      [string]$Engine = "C:\Program Files\Epic Games\UE_5.8", [string]$Out = "", [int]$Minutes = 20)

$editor = Join-Path $Engine "Engine\Binaries\Win64\UnrealEditor.exe"
$saved = Join-Path (Split-Path $Project) "Saved"
$notes = Join-Path $saved "Film\$Name.txt"
if (Test-Path $notes) { Remove-Item $notes }
$arguments = @("`"$Project`"")
if ($Map) { $arguments += $Map }
$arguments += @("-game", "-RenderOffScreen", "-ResX=$Width", "-ResY=$Height", "-benchmark", "-fps=30", "-ExecCmds=`"$Commands`"")
if ($Extra) { $arguments += $Extra.Split(" ") }
$process = Start-Process $editor -ArgumentList $arguments -PassThru -WindowStyle Hidden
if (-not $process.WaitForExit($Minutes * 60000)) { $process.Kill(); "TIMEOUT"; exit 1 }
if (-not (Test-Path $notes)) { "NO NOTES: the film did not finish (look at Saved\Logs)"; exit 1 }
$text = Get-Content $notes
$last = $text | Select-Object -Last 1
$last
if ($last -notmatch "^OK (\d+) frames in (.+)$") { exit 1 }
$folder = $Matches[2]
if (-not $Out) { $Out = Join-Path $saved "Film\$Name.mp4" }
& ffmpeg -y -loglevel error -framerate 30 -i (Join-Path $folder "f_%05d.png") -c:v libx264 -preset medium -crf 23 -pix_fmt yuv420p $Out
if (Test-Path $Out) {
    "$Out ($([math]::Round((Get-Item $Out).Length / 1MB, 1)) MB)"
    Remove-Item $folder -Recurse -Force
}
