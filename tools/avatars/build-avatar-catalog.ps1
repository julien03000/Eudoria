<#
.SYNOPSIS
    Generates the avatar catalog of the core from its source description.
.DESCRIPTION
    Reads tools\avatars\avatar-catalog-source.json (stable identifiers, and the names they have in the
    Mutable object) and writes core\src\Eudoria.Core.Avatars\AvatarCatalog\<id>.json, which only holds
    the stable identifiers. Same source, same file, byte for byte.
    Sub-step 2.3 will generate the source itself from the Mutable object, with a test that compares them.
.PARAMETER Check
    Writes nothing: fails if the catalog of the core is not exactly the one the source gives.
.PARAMETER Source
    Another source file (tests).
.PARAMETER OutputDirectory
    Another output directory (tests).
#>
[CmdletBinding()]
param(
    [switch]$Check,
    [string]$Source,
    [string]$OutputDirectory
)

$ErrorActionPreference = 'Stop'
if (-not $Source) { $Source = Join-Path $PSScriptRoot 'avatar-catalog-source.json' }
if (-not $OutputDirectory) { $OutputDirectory = Join-Path $PSScriptRoot '..\..\core\src\Eudoria.Core.Avatars\AvatarCatalog' }

function Assert-Identifiers([string[]]$Ids, [string]$What) {
    if ($Ids.Count -eq 0) { throw "$What is empty." }
    foreach ($id in $Ids) {
        if ($id -cnotmatch '^[a-z0-9]+(-[a-z0-9]+)*$') { throw "$What : '$id' is not a lower-case identifier." }
    }
    if (@($Ids | Sort-Object -Unique).Count -ne $Ids.Count) { throw "$What : repeated identifier." }
}

# Every string written below is a checked identifier: no JSON escaping is needed.
function Format-List([string[]]$Ids) { '[' + (($Ids | ForEach-Object { '"' + $_ + '"' }) -join ', ') + ']' }

function Get-Sorted([string[]]$Ids) {
    $sorted = [string[]]$Ids.Clone()
    [Array]::Sort($sorted, [StringComparer]::Ordinal)
    , $sorted
}

$data = Get-Content -LiteralPath $Source -Raw -Encoding UTF8 | ConvertFrom-Json
$bases = Get-Sorted @($data.face.bases | ForEach-Object { $_.id })
$faces = Get-Sorted @($data.face.faces | ForEach-Object { $_.id })
$optionIds = Get-Sorted @($data.options | ForEach-Object { $_.id })
Assert-Identifiers @($data.id) 'id'
Assert-Identifiers $bases 'face.bases'
Assert-Identifiers $faces 'face.faces'
Assert-Identifiers $optionIds 'options'
if ($bases -cnotcontains $data.defaultBase) { throw "defaultBase '$($data.defaultBase)' is not a base." }

$optionLines = @()
$defaults = @()
foreach ($optionId in $optionIds) {
    $option = @($data.options | Where-Object { $_.id -ceq $optionId })[0]
    $values = Get-Sorted @($option.values | ForEach-Object { $_.id })
    Assert-Identifiers $values "option $optionId"
    if ($values -cnotcontains $option.default) { throw "option $optionId : default '$($option.default)' is not one of its values." }
    $optionLines += '    "' + $optionId + '": ' + (Format-List $values)
    $defaults += '"' + $optionId + '": "' + $option.default + '"'
}

$lines = @(
    '{'
    '  "id": "' + $data.id + '",'
    '  "formatVersion": ' + [int]$data.formatVersion + ','
    '  "face": {'
    '    "bases": ' + (Format-List $bases) + ','
    '    "faces": ' + (Format-List $faces) + ','
    '    "maxMix": ' + [int]$data.face.maxMix
    '  },'
    '  "options": {'
    ($optionLines -join ",`n")
    '  },'
    '  "defaultAvatar": {'
    '    "formatVersion": ' + [int]$data.formatVersion + ','
    '    "catalog": "' + $data.id + '",'
    '    "face": { "base": "' + $data.defaultBase + '", "mix": {} },'
    '    "options": { ' + ($defaults -join ', ') + ' }'
    '  }'
    '}'
)
$text = ($lines -join "`n") + "`n"
$path = Join-Path $OutputDirectory "$($data.id).json"

if ($Check) {
    $existing = if (Test-Path -LiteralPath $path) { [IO.File]::ReadAllText((Resolve-Path -LiteralPath $path)) -replace "`r`n", "`n" } else { '' }
    if ($existing -cne $text) {
        Write-Error "$path is not up to date: run tools\avatars\build-avatar-catalog.ps1." -ErrorAction Continue
        exit 1
    }
    Write-Host "$path is up to date."
    exit 0
}

[IO.File]::WriteAllText([IO.Path]::GetFullPath($path), $text, (New-Object Text.UTF8Encoding $false))
Write-Host "Written: $path"
exit 0
