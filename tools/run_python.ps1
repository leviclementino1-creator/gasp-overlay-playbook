# Runs an editor Python script in a commandlet (no editor window) and prints the report file it writes.
#   & tools\run_python.ps1 -Project C:\MyGame\MyGame.uproject -Script python\example_build_overlay.py [-Report example_build_overlay.txt] [-Render]
#
# Why each line is here:
# - The script is checked with "python -m py_compile" first: a syntax error in a commandlet is SILENT (the commandlet
#   exits, the old report stays, and you read yesterday's numbers as today's).
# - The report's date is checked against the start of the run for the same reason.
# - Forward slashes in -script=: backslashes are eaten on the way in.
# - -nullrhi unless -Render: faster, but Niagara compiles and the FBX exporter need a renderer
#   (for the exporter also -AllowCommandletRendering).
# - Never while the editor has the SAME project open: two processes save the same packages.
param([Parameter(Mandatory = $true)][string]$Project, [Parameter(Mandatory = $true)][string]$Script, [string]$Report = "",
      [string]$Engine = "C:\Program Files\Epic Games\UE_5.8", [switch]$Render, [int]$Minutes = 20)

$Script = (Resolve-Path $Script).Path
if (Get-Command python -ErrorAction SilentlyContinue) {
    & python -m py_compile $Script
    if ($LASTEXITCODE -ne 0) { "SYNTAX ERROR in ${Script}: not run"; exit 1 }
}
if (-not $Report) { $Report = [IO.Path]::GetFileNameWithoutExtension($Script) + ".txt" }
$reportPath = Join-Path (Join-Path (Split-Path $Project) "Saved") $Report
$started = Get-Date
$cmd = Join-Path $Engine "Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$arguments = @("`"$Project`"", "-run=pythonscript", "-script=`"$($Script.Replace('\', '/'))`"", "-unattended", "-nopause", "-nosplash")
if (-not $Render) { $arguments += "-nullrhi" } else { $arguments += "-AllowCommandletRendering" }
$process = Start-Process $cmd -ArgumentList $arguments -PassThru -WindowStyle Hidden
if (-not $process.WaitForExit($Minutes * 60000)) { $process.Kill(); "TIMEOUT after $Minutes minutes"; exit 1 }
if (-not (Test-Path $reportPath) -or (Get-Item $reportPath).LastWriteTime -lt $started) {
    "NO NEW REPORT ($reportPath): the script failed before writing it. Look at Saved\Logs\<project>.log"
    exit 1
}
Get-Content $reportPath
