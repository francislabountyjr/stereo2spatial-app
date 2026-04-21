param(
    [string]$RepoRoot = ""
)

$ErrorActionPreference = "Stop"

function Resolve-RepoRoot {
    param([string]$PreferredRoot)

    if ($PreferredRoot) {
        return (Resolve-Path -LiteralPath $PreferredRoot).Path
    }

    if (-not $PSScriptRoot) {
        throw "PSScriptRoot is not available."
    }

    return (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
}

function Test-IsIncludedTextFile {
    param([string]$Path)

    $leaf = [System.IO.Path]::GetFileName($Path)
    $extension = [System.IO.Path]::GetExtension($Path)
    if ($leaf -in @(".gitignore", ".gitattributes", ".editorconfig")) {
        return $true
    }

    return $extension -in @(
        ".cpp",
        ".c",
        ".h",
        ".hpp",
        ".idl",
        ".xaml",
        ".xml",
        ".config",
        ".props",
        ".targets",
        ".vcxproj",
        ".filters",
        ".sln",
        ".ps1",
        ".psd1",
        ".md",
        ".txt",
        ".json",
        ".yml",
        ".yaml"
    )
}

function Test-IsExcludedPath {
    param(
        [string]$FullPath,
        [string[]]$ExcludedRoots
    )

    foreach ($excludedRoot in $ExcludedRoots) {
        if ($FullPath.StartsWith($excludedRoot, [System.StringComparison]::OrdinalIgnoreCase)) {
            return $true
        }
    }

    return $false
}

$resolvedRepoRoot = Resolve-RepoRoot -PreferredRoot $RepoRoot
$excludedRoots = @(
    ".app_state",
    ".artifacts",
    ".deps",
    ".vs",
    "spec.md",
    "StoreSubmissionPrep.local.md",
    "StoreSubmissionPrep.md",
    "Stereo2Spatial\packages",
    "Stereo2Spatial\Stereo2Spatial\packages",
    "Stereo2Spatial\x64",
    "Stereo2Spatial\ARM64",
    "Stereo2Spatial\Win32",
    "Stereo2Spatial\Stereo2Spatial\AppPackages",
    "Stereo2Spatial\Stereo2Spatial\Generated Files"
) | ForEach-Object {
    [System.IO.Path]::GetFullPath((Join-Path $resolvedRepoRoot $_)).TrimEnd('\')
}

$candidateFiles = Get-ChildItem -Path $resolvedRepoRoot -Recurse -File -ErrorAction SilentlyContinue | Where-Object {
    (Test-IsIncludedTextFile -Path $_.FullName) -and
    -not (Test-IsExcludedPath -FullPath $_.FullName -ExcludedRoots $excludedRoots)
}

$failures = New-Object System.Collections.Generic.List[string]

foreach ($file in $candidateFiles) {
    $content = [System.IO.File]::ReadAllText($file.FullName)
    $displayPath = $file.FullName.Substring($resolvedRepoRoot.Length).TrimStart('\')

    if ($content -match '(?m)[ \t]+$') {
        $failures.Add("$displayPath has trailing whitespace.")
    }

    if ($content.Length -gt 0 -and -not ($content.EndsWith("`n"))) {
        $failures.Add("$displayPath is missing a final newline.")
    }

    if ($content -match '(?m)^(<<<<<<<|=======|>>>>>>>)( .*)?$') {
        $failures.Add("$displayPath contains unresolved merge markers.")
    }
}

if ($failures.Count -gt 0) {
    Write-Host "Text hygiene check failed:"
    $failures | ForEach-Object { Write-Host " - $_" }
    throw "Tracked text hygiene validation failed."
}

Write-Host "Text hygiene check passed for $($candidateFiles.Count) files."
