<#
.SYNOPSIS
    Packages the EUDORIA PC client (Win64, Development: cooked, console and profiling kept) out of the repository.
.DESCRIPTION
    Uses the engine's RunUAT BuildCookRun. Output: E:\Dev\Builds\Eudoria\Windows\Eudoria.exe (rule "everything on
    E:"; never versioned). The render test content must be in place first (setup-render-test.ps1 -BuildMap).
    Long the first time (cooking, shader compilation): run it with the editor closed, PC otherwise idle
    (16 GB of RAM). Log: E:\Dev\Builds\Eudoria-package.log
.EXAMPLE
    .\tools\dev\package-client.ps1
#>
[CmdletBinding()]
param(
    [string]$ArchiveDirectory = 'E:\Dev\Builds\Eudoria',
    [ValidateSet('Development', 'Shipping')]
    [string]$Configuration = 'Development'
)

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'Unreal.ps1')

Assert-EudoriaEditorClosed
$runUat = Get-EudoriaEnginePath 'Engine\Build\BatchFiles\RunUAT.bat'
New-Item -ItemType Directory -Force -Path $ArchiveDirectory | Out-Null
$logFile = Join-Path (Split-Path -Parent $ArchiveDirectory) 'Eudoria-package.log'

$started = Get-Date
# RunUAT writes a lot: keep everything in the log file, show only the end.
& $runUat BuildCookRun "-project=$script:UProject" -platform=Win64 "-clientconfig=$Configuration" `
    -build -cook -stage -pak -archive "-archivedirectory=$ArchiveDirectory" -nop4 -utf8output -unattended *> $logFile
$exitCode = $LASTEXITCODE
$minutes = [math]::Round(((Get-Date) - $started).TotalMinutes, 1)

Get-Content -LiteralPath $logFile -Tail 15 | ForEach-Object { Write-Host $_ }
if ($exitCode -ne 0) { throw "Packaging failed (exit code $exitCode) after $minutes min. Log: $logFile" }

$exe = Join-Path $ArchiveDirectory 'Windows\Eudoria.exe'
if (-not (Test-Path -LiteralPath $exe)) { throw "Packaging reported success but $exe is missing. Log: $logFile" }
$size = (Get-ChildItem -LiteralPath (Join-Path $ArchiveDirectory 'Windows') -Recurse -File | Measure-Object Length -Sum).Sum
Write-Host ("Packaged in {0} min: {1} ({2:N1} GB)" -f $minutes, $exe, ($size / 1GB))
