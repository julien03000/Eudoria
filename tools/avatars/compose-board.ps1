<#
.SYNOPSIS
    Assembles captures (PNG) into one labelled board (JPEG), for the avatar comparisons of plan 2.3.
.DESCRIPTION
    Captures come from unreal/Scripts/capture_avatar_boards.py. Each cell = one capture, scaled to -Cell pixels, with its
    label above it; -Columns cells per row. A missing capture leaves a grey cell marked "absent" (never hidden).
    Uses System.Drawing (part of Windows PowerShell): nothing to install.
.EXAMPLE
    .\compose-board.ps1 -Dir ..\..\unreal\Saved\AvatarBoards\morphs -Out board.jpg -Columns 4 `
        -Cells 'Ada_made_face=Ada (Epic)', 'Ada_morph_face=Ada (morphose 100 %)'
#>
param(
    [Parameter(Mandatory)][string]$Dir,
    [Parameter(Mandatory)][string]$Out,
    # "file name without .png=label" (label optional: the file name is used)
    [Parameter(Mandatory)][string[]]$Cells,
    [int]$Columns = 5,
    [int]$Cell = 360,
    [string]$Title = ''
)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing

$band = 28
$titleBand = if ($Title) { 40 } else { 0 }
$rows = [math]::Ceiling($Cells.Count / $Columns)
$board = New-Object System.Drawing.Bitmap ($Columns * $Cell), ($titleBand + $rows * ($Cell + $band))
$g = [System.Drawing.Graphics]::FromImage($board)
try {
    $g.Clear([System.Drawing.Color]::White)
    $g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
    $font = New-Object System.Drawing.Font 'Segoe UI', 11, ([System.Drawing.FontStyle]::Bold)
    $titleFont = New-Object System.Drawing.Font 'Segoe UI', 15, ([System.Drawing.FontStyle]::Bold)
    $black = [System.Drawing.Brushes]::Black
    if ($Title) { $g.DrawString($Title, $titleFont, $black, 8, 6) }
    for ($i = 0; $i -lt $Cells.Count; $i++) {
        $name, $label = $Cells[$i] -split '=', 2
        if (-not $label) { $label = $name }
        $x = ($i % $Columns) * $Cell
        $y = $titleBand + [math]::Floor($i / $Columns) * ($Cell + $band)
        $g.DrawString($label, $font, $black, ($x + 6), ($y + 4))
        $file = Join-Path $Dir "$name.png"
        if (Test-Path $file) {
            $image = [System.Drawing.Image]::FromFile((Resolve-Path $file))
            try { $g.DrawImage($image, $x, ($y + $band), $Cell, $Cell) } finally { $image.Dispose() }
        } else {
            $g.FillRectangle([System.Drawing.Brushes]::LightGray, $x, ($y + $band), $Cell, $Cell)
            $g.DrawString('absent', $font, $black, ($x + 6), ($y + $band + 6))
        }
    }
    $codec = [System.Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | Where-Object MimeType -eq 'image/jpeg'
    $quality = New-Object System.Drawing.Imaging.EncoderParameters 1
    $quality.Param[0] = New-Object System.Drawing.Imaging.EncoderParameter ([System.Drawing.Imaging.Encoder]::Quality), 88L
    $board.Save($ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Out), $codec, $quality)
} finally {
    $g.Dispose(); $board.Dispose()
}
Write-Host ("Board: {0} ({1} cells, {2} columns)" -f $Out, $Cells.Count, $Columns)
