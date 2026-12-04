<#
.SYNOPSIS
    Tests tools/dev/setup-avatars.ps1 on a small fake "Mutable Sample" (no Epic content needed, a few seconds).
.DESCRIPTION
    Plan 2.3, section 5: on an empty project everything is put in place; run again, nothing changes; a file
    removed or modified is reported (-Check) and put back; a source that differs from the record is refused.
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
    New-File (Join-Path $content 'MetaHumans\Body\SKM_Body.uasset') 'body'
    New-File (Join-Path $content 'MetaHumans\Body\SKM_Body.ubulk') 'body bulk data'
    New-File (Join-Path $content 'MetaHumans\Body\SKM_Body_Other.uasset') 'not listed: must not be copied'
    New-File (Join-Path $content 'MetaHumans\Head\T_Face.uasset') 'face'
    New-File (Join-Path $content 'Showcase\COs\CO_Avatar.uasset') 'customizable object'
    New-File $list "# comment`n`n/Game/MetaHumans/Body/SKM_Body`n/Game/MetaHumans/Head/T_Face    # soft (customizable object)`n/Game/Showcase/COs/CO_Avatar`n"
    $common = @('-Source', $source, '-Destination', $destination, '-ListPath', $list, '-ManifestPath', $manifest)

    Assert-Case 'missing source folder is reported' (Invoke-Setup (@('-Source', (Join-Path $root 'Nowhere')) + $common[2..7])) 1 @('Source not found')
    Assert-Case 'no record yet: asks for -WriteManifest' (Invoke-Setup $common) 1 @('-WriteManifest')
    Remove-Item -LiteralPath (Join-Path $root 'Project') -Recurse -Force

    Assert-Case 'record of the untouched sample' (Invoke-Setup ($common + '-WriteManifest')) 0 @('Manifest written: 4 files')
    Assert-Case 'empty project: everything copied' (Invoke-Setup $common) 0 @('4 copied, 0 restored, 0 already in place', 'OK:')
    if (Test-Path -LiteralPath (Join-Path $destination 'MetaHumans\Body\SKM_Body_Other.uasset')) { $failures.Add('an unlisted file was copied') }

    $before = Get-TreeHashes $destination
    Assert-Case 'run again: nothing changes' (Invoke-Setup $common) 0 @('0 copied, 0 restored, 4 already in place')
    if (Compare-Object @($before) @(Get-TreeHashes $destination)) { $failures.Add('run again: the project changed') }

    Remove-Item -LiteralPath (Join-Path $destination 'MetaHumans\Head\T_Face.uasset')
    Assert-Case 'removed file: reported by -Check' (Invoke-Setup ($common + '-Check')) 1 @('Missing: MetaHumans/Head/T_Face.uasset')
    Assert-Case 'removed file: copied again' (Invoke-Setup $common) 0 @('1 copied, 0 restored, 3 already in place')

    [IO.File]::WriteAllText((Join-Path $destination 'MetaHumans\Body\SKM_Body.ubulk'), 'edited by hand')
    Assert-Case 'modified file: reported by -Check' (Invoke-Setup ($common + '-Check')) 1 @('Different from the recorded copy: MetaHumans/Body/SKM_Body.ubulk')
    Assert-Case 'modified file: restored' (Invoke-Setup $common) 0 @('Restored (was different): MetaHumans/Body/SKM_Body.ubulk', '0 copied, 1 restored, 3 already in place')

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
