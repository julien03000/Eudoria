<#
.SYNOPSIS
    Runs the render benchmark of the test scene and gathers every measurement (sub-step 1.7, plan § 7).
.DESCRIPTION
    1. Launches the client on the test map with -EudoriaBenchmark (unattended: the game quits at the end).
    2. Meanwhile, once per second, from outside the game: RAM of the process (private, working set), free RAM of
       the system, page file use, video memory of the process and of the graphics card (Windows GPU counters,
       read through WMI because their display names are translated on a French Windows).
    3. After the run: reads the game's results (JSON) and its CSV profile, splits the CSV by the segment markers
       ("Eudoria/<segment>/begin|end") for the render thread, RHI and GPU times and the video memory seen by the
       engine, then writes everything to E:\Dev\Perf\<date>-<tag>\ (raw files + summary.json + summary.md).
    Do not touch the PC during the run (about 16 minutes with the default levels).
.EXAMPLE
    .\tools\dev\measure-render.ps1 -Tag campagne1-16go
    .\tools\dev\measure-render.ps1 -Tag essai -Levels 2x1 -Windowed
    .\tools\dev\measure-render.ps1 -Tag hwrt -Levels 2x2 -ExtraArgs '-dx12','-ini:Engine:[/Script/Engine.RendererSettings]:r.Lumen.HardwareRayTracing=1'
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory)] [ValidatePattern('^[A-Za-z0-9_-]+$')] [string]$Tag,
    [string]$Levels = '2x2,3x2,1x2,4x1',
    [ValidateSet('Packaged', 'Editor')] [string]$Build = 'Packaged',
    # The game itself, not the small launcher Windows\Eudoria.exe (which starts it and only waits).
    [string]$PackagedExe = 'E:\Dev\Builds\Eudoria\Windows\Eudoria\Binaries\Win64\Eudoria.exe',
    [int]$ResX = 1920,
    [int]$ResY = 1080,
    [switch]$Windowed,
    [string[]]$ExtraArgs = @(),
    [string]$OutputRoot = 'E:\Dev\Perf',
    [int]$TimeoutMinutes = 40
)

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'Unreal.ps1')

# --- Where the game writes its files ----------------------------------------------------------------
if ($Build -eq 'Packaged') {
    if (-not (Test-Path -LiteralPath $PackagedExe)) { throw "Packaged client not found: $PackagedExe. Run .\tools\dev\package-client.ps1 first." }
    $exe = $PackagedExe
    $savedDir = Join-Path $PackagedExe '..\..\..\Saved' | Resolve-Path -ErrorAction SilentlyContinue
    if (-not $savedDir) { $savedDir = [IO.Path]::GetFullPath((Join-Path $PackagedExe '..\..\..\Saved')) }
    $gameArgs = @('/Game/RenderTest/L_RenderTest')
} else {
    Assert-EudoriaEditorClosed
    $exe = Get-EudoriaEnginePath 'Engine\Binaries\Win64\UnrealEditor.exe'
    $savedDir = Join-Path $script:RepoRoot 'unreal\Saved'
    $gameArgs = @("`"$script:UProject`"", '/Game/RenderTest/L_RenderTest', '-game')
}
# @(...) keeps an array: a one-element array would otherwise become a plain string and glue to the next argument.
$display = @(if ($Windowed) { '-windowed' } else { '-fullscreen' })
$gameArgs += $display + @("-ResX=$ResX", "-ResY=$ResY", '-EudoriaBenchmark', "-EudoriaBenchmarkLevels=$Levels", "-EudoriaBenchmarkTag=$Tag") + $ExtraArgs

$runDir = Join-Path $OutputRoot ('{0}-{1}' -f (Get-Date -Format 'yyyyMMdd-HHmm'), $Tag)
New-Item -ItemType Directory -Force -Path $runDir | Out-Null
$benchDir = Join-Path $savedDir 'Benchmarks'
$csvDir = Join-Path $savedDir 'Profiling\CSV'
$started = Get-Date

function Get-FreeRamMB { [math]::Round((Get-CimInstance Win32_OperatingSystem).FreePhysicalMemory / 1KB) }

# --- Baseline, then the run ---------------------------------------------------------------------------
$baseline = [pscustomobject]@{
    FreeRamMB      = Get-FreeRamMB
    TotalRamMB     = [math]::Round((Get-CimInstance Win32_ComputerSystem).TotalPhysicalMemory / 1MB)
    GpuDedicatedMB = [math]::Round(((Get-CimInstance Win32_PerfFormattedData_GPUPerformanceCounters_GPUAdapterMemory | Measure-Object DedicatedUsage -Sum).Sum) / 1MB)
    Processes      = (Get-Process | Sort-Object WorkingSet64 -Descending | Select-Object -First 8 | ForEach-Object { '{0} {1:N0} MB' -f $_.Name, ($_.WorkingSet64 / 1MB) }) -join '; '
}
Write-Host ("Before the run: {0} MB of RAM free out of {1} MB; video memory already used: {2} MB." -f $baseline.FreeRamMB, $baseline.TotalRamMB, $baseline.GpuDedicatedMB)
Write-Host "Launching: $exe $($gameArgs -join ' ')"
Write-Host 'Do not touch the PC until the game closes by itself.'

$process = Start-Process -FilePath $exe -ArgumentList $gameArgs -PassThru
$samples = New-Object System.Collections.Generic.List[object]
$deadline = $started.AddMinutes($TimeoutMinutes)
while (-not $process.HasExited) {
    if ((Get-Date) -gt $deadline) {
        Stop-Process -Id $process.Id -Force
        throw "The benchmark did not finish within $TimeoutMinutes minutes: game stopped. Partial data in $runDir."
    }
    try {
        $process.Refresh()
        $gpu = Get-CimInstance Win32_PerfFormattedData_GPUPerformanceCounters_GPUProcessMemory |
            Where-Object { $_.Name -like "pid_$($process.Id)_*" } | Measure-Object DedicatedUsage -Sum
        $adapter = Get-CimInstance Win32_PerfFormattedData_GPUPerformanceCounters_GPUAdapterMemory | Measure-Object DedicatedUsage -Sum
        $pageFile = Get-CimInstance Win32_PageFileUsage | Measure-Object CurrentUsage -Sum
        $samples.Add([pscustomobject]@{
            Seconds         = [math]::Round(((Get-Date) - $started).TotalSeconds)
            PrivateMB       = [math]::Round($process.PrivateMemorySize64 / 1MB)
            WorkingSetMB    = [math]::Round($process.WorkingSet64 / 1MB)
            FreeRamMB       = Get-FreeRamMB
            PageFileUsedMB  = [int]$pageFile.Sum
            GpuProcessMB    = [math]::Round($gpu.Sum / 1MB)
            GpuAdapterMB    = [math]::Round($adapter.Sum / 1MB)
        })
    } catch {
        # The process may have just exited between two reads: the loop condition ends it.
    }
    Start-Sleep -Seconds 1
}
$samples | Export-Csv -LiteralPath (Join-Path $runDir 'external-samples.csv') -NoTypeInformation -Encoding UTF8
Write-Host ("Game closed after {0:N1} min." -f ((Get-Date) - $started).TotalMinutes)

# --- The game's own results -------------------------------------------------------------------------
$json = Get-ChildItem -LiteralPath $benchDir -Filter 'benchmark-*.json' -ErrorAction SilentlyContinue |
    Where-Object { $_.LastWriteTime -gt $started } | Sort-Object LastWriteTime | Select-Object -Last 1
if (-not $json) { throw "No benchmark result written by the game in $benchDir (see its log in $savedDir\Logs)." }
Copy-Item -LiteralPath $json.FullName -Destination $runDir
$result = Get-Content -LiteralPath $json.FullName -Raw | ConvertFrom-Json

$csv = Get-ChildItem -LiteralPath $csvDir -Filter '*.csv' -ErrorAction SilentlyContinue |
    Where-Object { $_.LastWriteTime -gt $started } | Sort-Object LastWriteTime | Select-Object -Last 1
$csvBySegment = @{}
if ($csv) {
    Copy-Item -LiteralPath $csv.FullName -Destination $runDir
    $lines = [IO.File]::ReadAllLines($csv.FullName)
    $header = $lines[0].Split(',')
    $column = @{}
    for ($i = 0; $i -lt $header.Count; $i++) { $column[$header[$i]] = $i }
    $wanted = 'FrameTime', 'GameThreadTime', 'RenderThreadTime', 'RHIThreadTime', 'GPUTime', 'GPUMem/LocalUsedMB', 'PhysicalUsedMB'
    $eventsIndex = $column['EVENTS']
    $current = $null
    $rows = $null
    for ($r = 1; $r -lt $lines.Count; $r++) {
        $cells = $lines[$r].Split(',')
        if ($cells.Count -lt $header.Count) { break }  # metadata rows at the end of the file
        if ($null -ne $eventsIndex -and $cells[$eventsIndex]) {
            foreach ($marker in ($cells[$eventsIndex] -split ';')) {
                # Markers look like "Eudoria/view-L2-R1-V3/begin##12.34" (the profiler appends the time).
                if ($marker -match '^Eudoria/(.+)/begin(##.*)?$') { $current = $Matches[1]; $rows = New-Object System.Collections.Generic.List[object] }
                elseif ($marker -match '^Eudoria/(.+)/end(##.*)?$' -and $current -eq $Matches[1]) { $csvBySegment[$current] = $rows; $current = $null }
            }
        }
        if ($current) {
            $row = @{}
            foreach ($name in $wanted) { if ($column.ContainsKey($name)) { $row[$name] = [double]$cells[$column[$name]] } }
            $rows.Add($row)
        }
    }
    # The last segment's "end" marker comes in the same frame as the profiler stop and may not be written.
    if ($current -and $rows.Count -gt 0) { $csvBySegment[$current] = $rows }
} else {
    Write-Warning "No CSV profile found in ${csvDir}: render thread and video memory per segment will be missing."
}

function Get-Median([double[]]$values) {
    if (-not $values -or $values.Count -eq 0) { return $null }
    $sorted = $values | Sort-Object
    return $sorted[[math]::Ceiling($sorted.Count * 0.5) - 1]
}

$segments = foreach ($s in $result.segments) {
    $rows = $csvBySegment[$s.name]
    [pscustomobject]@{
        Name              = $s.name
        Kind              = $s.kind
        Level             = [int]$s.level
        Run               = [int]$s.run
        View              = [int]$s.view
        FpsMean           = [math]::Round($s.fpsMean, 1)
        FpsMedian         = [math]::Round($s.fpsMedian, 1)
        Low1PercentFps    = [math]::Round($s.low1PercentFps, 1)
        P99FrameMs        = [math]::Round($s.p99FrameMs, 1)
        MaxFrameMs        = [math]::Round($s.maxFrameMs, 1)
        Over33Ms          = [int]$s.over33Ms
        Over100Ms         = [int]$s.over100Ms
        GameMs            = if ($rows) { [math]::Round((Get-Median ($rows | ForEach-Object { $_['GameThreadTime'] })), 2) } else { [math]::Round($s.gameMsMedian, 2) }
        RenderThreadMs    = if ($rows) { [math]::Round((Get-Median ($rows | ForEach-Object { $_['RenderThreadTime'] })), 2) } else { $null }
        RhiThreadMs       = if ($rows) { [math]::Round((Get-Median ($rows | ForEach-Object { $_['RHIThreadTime'] })), 2) } else { $null }
        GpuMs             = if ($rows) { [math]::Round((Get-Median ($rows | ForEach-Object { $_['GPUTime'] })), 2) } else { [math]::Round($s.gpuMsMedian, 2) }
        VramEngineMaxMB   = if ($rows) { [math]::Round((($rows | ForEach-Object { $_['GPUMem/LocalUsedMB'] }) | Measure-Object -Maximum).Maximum) } else { $null }
        MinFreeRamMB      = [int]$s.minAvailablePhysicalMB
        CsvFrames         = if ($rows) { $rows.Count } else { 0 }
    }
}

# --- Per level: all its views and traverses, every run ------------------------------------------------
$levelNames = @{ 0 = 'Basse'; 1 = 'Moyenne'; 2 = 'Haute'; 3 = 'Épique'; 4 = 'Cinématique' }
$byLevel = foreach ($group in ($segments | Where-Object Kind -ne 'warmup' | Group-Object Level)) {
    $g = $group.Group
    [pscustomobject]@{
        Level           = [int]$group.Name
        Name            = $levelNames[[int]$group.Name]
        Runs            = ($g | Select-Object -ExpandProperty Run -Unique).Count
        FpsMedianMin    = ($g | Measure-Object FpsMedian -Minimum).Minimum
        FpsMedianMean   = [math]::Round(($g | Measure-Object FpsMedian -Average).Average, 1)
        Low1PercentMin  = ($g | Measure-Object Low1PercentFps -Minimum).Minimum
        P99MsMax        = ($g | Measure-Object P99FrameMs -Maximum).Maximum
        MaxFrameMs      = ($g | Measure-Object MaxFrameMs -Maximum).Maximum
        Over100Ms       = ($g | Measure-Object Over100Ms -Sum).Sum
        GameMsMedian    = Get-Median ($g | ForEach-Object { $_.GameMs })
        RenderMsMedian  = Get-Median ($g | Where-Object { $null -ne $_.RenderThreadMs } | ForEach-Object { $_.RenderThreadMs })
        GpuMsMedian     = Get-Median ($g | ForEach-Object { $_.GpuMs })
        VramEngineMaxMB = ($g | Measure-Object VramEngineMaxMB -Maximum).Maximum
    }
}
$warmup = $segments | Where-Object Kind -eq 'warmup'
$external = [pscustomobject]@{
    MaxPrivateMB      = ($samples | Measure-Object PrivateMB -Maximum).Maximum
    MaxWorkingSetMB   = ($samples | Measure-Object WorkingSetMB -Maximum).Maximum
    MinFreeRamMB      = ($samples | Measure-Object FreeRamMB -Minimum).Minimum
    MaxPageFileUsedMB = ($samples | Measure-Object PageFileUsedMB -Maximum).Maximum
    MaxGpuProcessMB   = ($samples | Measure-Object GpuProcessMB -Maximum).Maximum
    MaxGpuAdapterMB   = ($samples | Measure-Object GpuAdapterMB -Maximum).Maximum
    Samples           = $samples.Count
}

[pscustomobject]@{
    Tag = $Tag; Levels = $Levels; Build = $Build; StartedAt = $started.ToString('s')
    Machine = [pscustomobject]@{ Adapter = $result.adapter; Driver = $result.driver; Rhi = $result.rhi; Cpu = $result.cpu; RamGB = $result.physicalMemoryGB; Resolution = $result.resolution; Engine = $result.engine; Configuration = $result.buildConfiguration }
    Baseline = $baseline; External = $external; ByLevel = $byLevel; Warmup = $warmup; Segments = $segments
} | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $runDir 'summary.json') -Encoding UTF8

# --- Markdown, ready for docs/perf -------------------------------------------------------------------
$md = New-Object System.Collections.Generic.List[string]
$md.Add("Mesure ``$Tag`` du $($started.ToString('yyyy-MM-dd HH:mm')) — $($result.adapter) ($($result.driver)), $($result.cpu), $($result.physicalMemoryGB) Go de RAM, $($result.resolution), $($result.rhi), Unreal $($result.engine), $($result.buildConfiguration).")
$md.Add('')
$md.Add('| Niveau | Images/s médianes (min. des segments / moyenne) | 1 % les plus lentes (min.) | 99e centile max. (ms) | Image la plus longue (ms) | Images > 100 ms | Game / Render / GPU (ms, médianes) | Mémoire vidéo max. (Unreal, Mo) |')
$md.Add('|---|---|---|---|---|---|---|---|')
foreach ($l in ($byLevel | Sort-Object Level)) {
    $md.Add(('| {0} ({1}) ×{2} | {3} / {4} | {5} | {6} | {7} | {8} | {9} / {10} / {11} | {12} |' -f $l.Name, $l.Level, $l.Runs, $l.FpsMedianMin, $l.FpsMedianMean, $l.Low1PercentMin, $l.P99MsMax, $l.MaxFrameMs, $l.Over100Ms, $l.GameMsMedian, $l.RenderMsMedian, $l.GpuMsMedian, $l.VramEngineMaxMB))
}
$md.Add('')
$md.Add(('Hors du jeu (1 mesure/s, {0} mesures) : RAM privée du jeu max. **{1} Mo** (working set {2} Mo) ; RAM libre du système min. **{3} Mo** (avant : {4} Mo) ; fichier d''échange max. {5} Mo ; mémoire vidéo dédiée du jeu max. **{6} Mo** (carte entière {7} Mo).' -f $external.Samples, $external.MaxPrivateMB, $external.MaxWorkingSetMB, $external.MinFreeRamMB, $baseline.FreeRamMB, $external.MaxPageFileUsedMB, $external.MaxGpuProcessMB, $external.MaxGpuAdapterMB))
$md.Add(('Chauffe (premier passage, jeté) : image la plus longue {0} ms, {1} image(s) > 100 ms.' -f (($warmup | Measure-Object MaxFrameMs -Maximum).Maximum), (($warmup | Measure-Object Over100Ms -Sum).Sum)))
$md | Set-Content -LiteralPath (Join-Path $runDir 'summary.md') -Encoding UTF8
$md | ForEach-Object { Write-Host $_ }
Write-Host ''
Write-Host "Everything is in $runDir"
