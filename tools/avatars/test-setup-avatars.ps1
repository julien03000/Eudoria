<#
.SYNOPSIS
    Tests tools/dev/setup-avatars.ps1 on a small fake "Mutable Sample" (no Epic content needed, a few seconds).
.DESCRIPTION
    Plan 2.3, section 5: on an empty project everything is put in place and retouched; run again, nothing changes;
    a file removed, modified or not retouched is reported (-Check) and put back; a source that differs from the record
    is refused; a retouch that fails, gives another result or touches another file is reported. The retouch is a fake
    PowerShell script here (the real one runs in the Unreal editor).
    Exit code 0 when every case passes, 1 otherwise.
.EXAMPLE
    .\tools\avatars\test-setup-avatars.ps1
#>
[CmdletBinding()]
param()

$ErrorActionPreference = 'Stop'
$setup = Join-Path $PSScriptRoot '..\dev\setup-avatars.ps1'
$root = Join-Path ([IO.Path]::GetTempPath()) ("eudoria-setup-avatars-test-" + [Guid]::NewGuid().ToString('N'))
$failures = New-Object System.Collections.Generic.List[string]

function New-File([string]$path, [string]$text) {
    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $path) | Out-Null
    [IO.File]::WriteAllText($path, $text)
}

function Invoke-Setup([string[]]$arguments) {
    $ErrorActionPreference = 'Continue'   # the script's own messages must not stop this test
    $output = & powershell.exe -NoProfile -ExecutionPolicy Bypass -File $setup @arguments 2>&1 | Out-String
    return [pscustomobject]@{ Code = $LASTEXITCODE; Output = $output }
}

function Assert-Case([string]$name, $result, [int]$code, [string[]]$mustContain = @()) {
    $ok = $result.Code -eq $code
    foreach ($text in $mustContain) { if (-not $result.Output.Contains($text)) { $ok = $false } }
    if ($ok) { Write-Host "PASS  $name" } else {
        $failures.Add($name)
        Write-Host "FAIL  $name (exit $($result.Code), expected $code)`n$($result.Output)"
    }
}

function Get-TreeHashes([string]$folder) {
    Get-ChildItem -LiteralPath $folder -Recurse -File | Sort-Object FullName |
        ForEach-Object { "$($_.FullName.Substring($folder.Length))|$($_.LastWriteTimeUtc.Ticks)|$((Get-FileHash -LiteralPath $_.FullName -Algorithm SHA1).Hash)" }
}

try {
    $source = Join-Path $root 'Sample'
    $content = Join-Path $source 'Content'
    $destination = Join-Path $root 'Project\Content'
    $list = Join-Path $root 'required-content.txt'
    $manifest = Join-Path $root 'required-content.sha1.json'
    $retouchManifest = Join-Path $root 'retouched-content.sha1.json'
    $fakeRetouch = Join-Path $root 'fake-retouch.ps1'
    # The fake retouch changes SKM_Body.uasset only; EUDORIA_FAKE_RETOUCH_MODE makes it misbehave.
    New-File $fakeRetouch @'
param([string]$Destination, [string]$ReportPath)
$mode = $env:EUDORIA_FAKE_RETOUCH_MODE
$target = Join-Path $Destination 'MetaHumans\Body\SKM_Body.uasset'
$wanted = if ($mode -eq 'other-result') { 'body retouched v2' } else { 'body retouched' }
$changed = @()
if ([IO.File]::ReadAllText($target) -ne $wanted) { [IO.File]::WriteAllText($target, $wanted); $changed += 'SKM_Body' }
if ($mode -eq 'touch-other') { [IO.File]::WriteAllText((Join-Path $Destination 'MetaHumans\Head\T_Face.uasset'), 'face touched') }
$errors = @(); if ($mode -eq 'error') { $errors += 'boom' }
[IO.File]::WriteAllText($ReportPath, (@{ changed = $changed; unchanged = @(); errors = $errors } | ConvertTo-Json))
'@
    New-File (Join-Path $content 'MetaHumans\Body\SKM_Body.uasset') 'body'
    New-File (Join-Path $content 'MetaHumans\Body\SKM_Body.ubulk') 'body bulk data'
    New-File (Join-Path $content 'MetaHumans\Body\SKM_Body_Other.uasset') 'not listed: must not be copied'
    New-File (Join-Path $content 'MetaHumans\Head\T_Face.uasset') 'face'
    New-File (Join-Path $content 'Showcase\COs\CO_Avatar.uasset') 'customizable object'
    New-File $list "# comment`n`n/Game/MetaHumans/Body/SKM_Body`n/Game/MetaHumans/Head/T_Face    # soft (customizable object)`n/Game/Showcase/COs/CO_Avatar`n"
    $common = @('-Source', $source, '-Destination', $destination, '-ListPath', $list, '-ManifestPath', $manifest,
        '-RetouchManifestPath', $retouchManifest, '-RetouchCommand', $fakeRetouch)
    $body = Join-Path $destination 'MetaHumans\Body\SKM_Body.uasset'

    Assert-Case 'missing source folder is reported' (Invoke-Setup (@('-Source', (Join-Path $root 'Nowhere')) + $common[2..11])) 1 @('Source not found')
    Assert-Case 'no record yet: asks for -WriteManifest' (Invoke-Setup $common) 1 @('-WriteManifest')
    Assert-Case 'record of the untouched sample' (Invoke-Setup ($common + '-WriteManifest')) 0 @('Manifest written: 4 files')
    Assert-Case 'no retouch record yet: asks for -WriteRetouchManifest' (Invoke-Setup $common) 1 @('-WriteRetouchManifest')
    Assert-Case 'record of the retouches' (Invoke-Setup ($common + '-WriteRetouchManifest')) 0 @('Retouch record written: 1 retouched file(s)')
    if ([IO.File]::ReadAllText($retouchManifest) -notmatch 'MetaHumans/Body/SKM_Body.uasset') { $failures.Add('the retouch record does not name the retouched file') }
    Remove-Item -LiteralPath (Join-Path $root 'Project') -Recurse -Force

    Assert-Case 'empty project: everything copied and retouched' (Invoke-Setup $common) 0 @('4 copied, 0 restored, 1 retouched, 0 already in place', 'OK:')
    if (Test-Path -LiteralPath (Join-Path $destination 'MetaHumans\Body\SKM_Body_Other.uasset')) { $failures.Add('an unlisted file was copied') }
    if ([IO.File]::ReadAllText($body) -ne 'body retouched') { $failures.Add('the retouched file is not retouched') }

    $before = Get-TreeHashes $destination
    Assert-Case 'run again: nothing changes' (Invoke-Setup $common) 0 @('0 copied, 0 restored, 0 retouched, 4 already in place')
    if (Compare-Object @($before) @(Get-TreeHashes $destination)) { $failures.Add('run again: the project changed') }
    Assert-Case 'check: all in place' (Invoke-Setup ($common + '-Check')) 0 @('OK:')

    Remove-Item -LiteralPath (Join-Path $destination 'MetaHumans\Head\T_Face.uasset')
    Assert-Case 'removed file: reported by -Check' (Invoke-Setup ($common + '-Check')) 1 @('Missing: MetaHumans/Head/T_Face.uasset')
    Assert-Case 'removed file: copied again' (Invoke-Setup $common) 0 @('1 copied, 0 restored, 0 retouched, 3 already in place')

    [IO.File]::WriteAllText((Join-Path $destination 'MetaHumans\Body\SKM_Body.ubulk'), 'edited by hand')
    Assert-Case 'modified file: reported by -Check' (Invoke-Setup ($common + '-Check')) 1 @('Different from the recorded copy: MetaHumans/Body/SKM_Body.ubulk')
    Assert-Case 'modified file: restored' (Invoke-Setup $common) 0 @('Restored (was different): MetaHumans/Body/SKM_Body.ubulk', '0 copied, 1 restored, 0 retouched, 3 already in place')

    [IO.File]::WriteAllText($body, 'body')
    Assert-Case 'untouched copy of a retouched file: reported by -Check' (Invoke-Setup ($common + '-Check')) 1 @('Not retouched: MetaHumans/Body/SKM_Body.uasset')
    Assert-Case 'untouched copy of a retouched file: retouched again' (Invoke-Setup $common) 0 @('0 copied, 0 restored, 1 retouched, 3 already in place')

    [IO.File]::WriteAllText($body, 'edited by hand')
    Assert-Case 'retouched file edited by hand: restored and retouched' (Invoke-Setup $common) 0 @('Restored (was different): MetaHumans/Body/SKM_Body.uasset', '0 copied, 1 restored, 1 retouched, 3 already in place')

    foreach ($case in @(
            @('other-result', 'Retouch result differs from the record (engine or script changed? check, then -WriteRetouchManifest): MetaHumans/Body/SKM_Body.uasset'),
            @('touch-other', 'Changed by the retouch but not in its record: MetaHumans/Head/T_Face.uasset'),
            @('error', 'Retouch error: boom'))) {
        [IO.File]::WriteAllText($body, 'body')
        $env:EUDORIA_FAKE_RETOUCH_MODE = $case[0]
        try { Assert-Case "retouch misbehaving ($($case[0])): reported" (Invoke-Setup $common) 1 @($case[1]) }
        finally { Remove-Item Env:\EUDORIA_FAKE_RETOUCH_MODE }
        Assert-Case "retouch misbehaving ($($case[0])): put right by the next run" (Invoke-Setup $common) 0 @('OK:')
    }

    [IO.File]::WriteAllText((Join-Path $content 'MetaHumans\Head\T_Face.uasset'), 'face, other Epic version')
    Assert-Case 'source differing from the record: refused' (Invoke-Setup $common) 1 @('Source file differs from the recorded copy (modified sample or other Epic version): MetaHumans/Head/T_Face.uasset')
    if ((Get-Content -LiteralPath (Join-Path $destination 'MetaHumans\Head\T_Face.uasset') -Raw) -ne 'face') { $failures.Add('a differing source file was copied') }
    [IO.File]::WriteAllText((Join-Path $content 'MetaHumans\Head\T_Face.uasset'), 'face')

    Remove-Item -LiteralPath (Join-Path $content 'Showcase\COs\CO_Avatar.uasset')
    Assert-Case 'package missing from the source: reported' (Invoke-Setup $common) 1 @('Package missing from the source: /Game/Showcase/COs/CO_Avatar', 'Recorded file missing from the source: Showcase/COs/CO_Avatar.uasset')
    Assert-Case 'incomplete source: no record written' (Invoke-Setup ($common + '-WriteManifest')) 1 @('Manifest NOT written')
}
finally {
    if (Test-Path -LiteralPath $root) { Remove-Item -LiteralPath $root -Recurse -Force }
}

if ($failures.Count -gt 0) {
    Write-Host "`n$($failures.Count) failure(s): $($failures -join '; ')"
    exit 1
}
Write-Host "`nAll setup-avatars cases pass."
exit 0
