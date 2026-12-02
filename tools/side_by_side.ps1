# Two films side by side, each with a label: the pack's original on the left, yours on the right.
#   & tools\side_by_side.ps1 -Left original.mp4 -Right overlay.mp4 -Out compare.mp4 [-LeftLabel "Pack original"] [-RightLabel "Overlay on GASP"] [-Slow 1]
# Each film is cut to its middle half (crop) so the body stays large. -Slow 4 plays it four times slower; the frame
# counter drawn top left is then the SOURCE frame number: say so when you ask someone which frame they mean.
# drawtext needs a font file on Windows (without one it fails).
param([Parameter(Mandatory = $true)][string]$Left, [Parameter(Mandatory = $true)][string]$Right, [Parameter(Mandatory = $true)][string]$Out,
      [string]$LeftLabel = "Original", [string]$RightLabel = "Overlay", [int]$Slow = 1, [string]$Font = "C\:/Windows/Fonts/arialbd.ttf")
$label = "drawtext=fontfile='$Font':text='{0}':x=20:y=h-60:fontsize=28:fontcolor=white:box=1:boxcolor=black@0.55:boxborderw=8"
$count = "drawtext=fontfile='$Font':text='%{n}':x=20:y=20:fontsize=24:fontcolor=white:box=1:boxcolor=black@0.55:boxborderw=6"
$filter = "[0:v]crop=iw/2:ih:iw/4:0,$($label -f $LeftLabel),$count,setpts=$Slow*PTS[a];" +
          "[1:v]crop=iw/2:ih:iw/4:0,$($label -f $RightLabel),setpts=$Slow*PTS[b];[a][b]hstack=inputs=2[v]"
& ffmpeg -y -loglevel error -i $Left -i $Right -filter_complex $filter -map "[v]" -r 30 -c:v libx264 -crf 22 -pix_fmt yuv420p $Out
if (Test-Path $Out) { "$Out ($([math]::Round((Get-Item $Out).Length / 1MB, 1)) MB)" }
