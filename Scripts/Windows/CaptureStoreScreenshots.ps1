[CmdletBinding()]
param(
    [string]$MsBuildPath,
    [string]$VsTestPath,
    [string]$Platform = "x64",
    [string]$Configuration = "Automation",
    [int]$Width = 3840,
    [int]$Height = 2160,
    [string[]]$Sections = @("Library", "Queue", "History", "Settings"),
    [string]$OutputRoot = "",
    [string]$AppUserModelId = "",
    [switch]$SkipPrepare
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

function Resolve-RepoRoot {
    return (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
}

function Resolve-VsTestPath {
    param([string]$PreferredPath)

    if (-not [string]::IsNullOrWhiteSpace($PreferredPath)) {
        if (-not (Test-Path -LiteralPath $PreferredPath)) {
            throw "vstest.console.exe not found at '$PreferredPath'."
        }

        return (Resolve-Path -LiteralPath $PreferredPath).Path
    }

    $command = Get-Command vstest.console.exe -ErrorAction SilentlyContinue
    if ($command) {
        return $command.Source
    }

    $candidates = @(
        "C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\TestWindow\vstest.console.exe",
        "C:\Program Files\Microsoft Visual Studio\18\Professional\Common7\IDE\CommonExtensions\Microsoft\TestWindow\vstest.console.exe",
        "C:\Program Files\Microsoft Visual Studio\18\Enterprise\Common7\IDE\CommonExtensions\Microsoft\TestWindow\vstest.console.exe",
        "C:\Program Files\Microsoft Visual Studio\17\Community\Common7\IDE\CommonExtensions\Microsoft\TestWindow\vstest.console.exe",
        "C:\Program Files\Microsoft Visual Studio\17\Professional\Common7\IDE\CommonExtensions\Microsoft\TestWindow\vstest.console.exe",
        "C:\Program Files\Microsoft Visual Studio\17\Enterprise\Common7\IDE\CommonExtensions\Microsoft\TestWindow\vstest.console.exe",
        "C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\Extensions\TestPlatform\vstest.console.exe",
        "C:\Program Files\Microsoft Visual Studio\17\Community\Common7\IDE\Extensions\TestPlatform\vstest.console.exe"
    )

    foreach ($candidate in $candidates) {
        if (Test-Path -LiteralPath $candidate) {
            return $candidate
        }
    }

    throw "vstest.console.exe not found. Pass -VsTestPath explicitly."
}

function New-DefaultOutputRoot {
    param([string]$RepoRoot)

    $timestamp = Get-Date -Format "yyyyMMdd-HHmmss"
    return Join-Path $RepoRoot ".artifacts\store_screenshots\$timestamp"
}

function Normalize-PathString {
    param([string]$PathValue)

    if ([string]::IsNullOrWhiteSpace($PathValue)) {
        return ""
    }

    try {
        return [System.IO.Path]::GetFullPath($PathValue).TrimEnd('\')
    }
    catch {
        return $PathValue.TrimEnd('\')
    }
}

function Test-RegisteredLooseFilePackage {
    param([string]$ManifestPath)

    if (-not (Test-Path -LiteralPath $ManifestPath)) {
        return $false
    }

    $installLocation = Normalize-PathString (Split-Path -Path $ManifestPath -Parent)
    return @(
        Get-AppxPackage -ErrorAction SilentlyContinue |
            Where-Object {
                (Normalize-PathString $_.InstallLocation) -eq $installLocation
            }
    ).Count -gt 0
}

$repoRoot = Resolve-RepoRoot
$resolvedVsTestPath = Resolve-VsTestPath -PreferredPath $VsTestPath
$prepareScriptPath = Join-Path $repoRoot "Scripts\Windows\PreparePackagedUIAutomation.ps1"
$uiAutomationManifestPath = Join-Path $repoRoot "Stereo2Spatial\$Platform\$Configuration\AppxManifest.xml"
$packagedUiTestsAssemblyPath = Join-Path $repoRoot "Stereo2Spatial\$Platform\$Configuration\PackagedUITests\Stereo2Spatial.PackagedUITests.dll"

$resolvedOutputRoot = if ([string]::IsNullOrWhiteSpace($OutputRoot)) {
    New-DefaultOutputRoot -RepoRoot $repoRoot
}
else {
    if ([System.IO.Path]::IsPathRooted($OutputRoot)) {
        $OutputRoot
    }
    else {
        Join-Path $repoRoot $OutputRoot
    }
}

$resolvedOutputRoot = [System.IO.Path]::GetFullPath($resolvedOutputRoot)
New-Item -ItemType Directory -Path $resolvedOutputRoot -Force | Out-Null

$sectionsValue = ($Sections | Where-Object { -not [string]::IsNullOrWhiteSpace($_) }) -join ","
if ([string]::IsNullOrWhiteSpace($sectionsValue)) {
    throw "At least one section must be supplied."
}

Write-Host "Stereo2Spatial store screenshot capture"
Write-Host "Repo root: $repoRoot"
Write-Host "VSTest: $resolvedVsTestPath"
Write-Host "Config/platform: $Configuration | $Platform"
Write-Host "Output root: $resolvedOutputRoot"
Write-Host "Capture size: ${Width}x${Height}"
Write-Host "Sections: $sectionsValue"
if (-not [string]::IsNullOrWhiteSpace($AppUserModelId)) {
    Write-Host "AppUserModelId override: $AppUserModelId"
}

$previousOutputDir = $env:STEREO2SPATIAL_STORE_SCREENSHOTS_OUTPUT_DIR
$previousWidth = $env:STEREO2SPATIAL_STORE_SCREENSHOTS_WIDTH
$previousHeight = $env:STEREO2SPATIAL_STORE_SCREENSHOTS_HEIGHT
$previousSections = $env:STEREO2SPATIAL_STORE_SCREENSHOTS_SECTIONS
$previousAppUserModelId = $env:STEREO2SPATIAL_TEST_APP_USER_MODEL_ID

try {
    if ($SkipPrepare) {
        Write-Host ""
        Write-Host "==> Skip packaged UI automation prep"
        Write-Host "Reusing the existing automation build and package registration."
    }
    else {
        Write-Host ""
        Write-Host "==> Prepare packaged UI automation"
        $prepareScriptArguments = @(
            "-NoProfile"
            "-ExecutionPolicy"
            "Bypass"
            "-File"
            $prepareScriptPath
            "-Platform"
            $Platform
            "-Configuration"
            $Configuration
        )
        if (-not [string]::IsNullOrWhiteSpace($MsBuildPath)) {
            $prepareScriptArguments += @("-MsBuildPath", $MsBuildPath)
        }

        & powershell @prepareScriptArguments
        if ($LASTEXITCODE -ne 0) {
            throw "PreparePackagedUIAutomation.ps1 failed."
        }
    }

    if (-not (Test-Path -LiteralPath $packagedUiTestsAssemblyPath)) {
        throw "Packaged UI test assembly not found at '$packagedUiTestsAssemblyPath'. Run PreparePackagedUIAutomation.ps1 first or rerun without -SkipPrepare."
    }

    if ($SkipPrepare -and [string]::IsNullOrWhiteSpace($AppUserModelId) -and -not (Test-RegisteredLooseFilePackage -ManifestPath $uiAutomationManifestPath)) {
        throw "The automation package is not currently registered at '$uiAutomationManifestPath'. Run PreparePackagedUIAutomation.ps1 first or rerun without -SkipPrepare."
    }

    $env:STEREO2SPATIAL_STORE_SCREENSHOTS_OUTPUT_DIR = $resolvedOutputRoot
    $env:STEREO2SPATIAL_STORE_SCREENSHOTS_WIDTH = $Width.ToString([System.Globalization.CultureInfo]::InvariantCulture)
    $env:STEREO2SPATIAL_STORE_SCREENSHOTS_HEIGHT = $Height.ToString([System.Globalization.CultureInfo]::InvariantCulture)
    $env:STEREO2SPATIAL_STORE_SCREENSHOTS_SECTIONS = $sectionsValue
    if (-not [string]::IsNullOrWhiteSpace($AppUserModelId)) {
        $env:STEREO2SPATIAL_TEST_APP_USER_MODEL_ID = $AppUserModelId
    }

    Write-Host ""
    Write-Host "==> Capture screenshots"
    & $resolvedVsTestPath `
        $packagedUiTestsAssemblyPath `
        "/Platform:$Platform" `
        "/TestCaseFilter:FullyQualifiedName~CaptureStoreSectionScreenshots"
    if ($LASTEXITCODE -ne 0) {
        throw "Store screenshot capture test failed."
    }
}
finally {
    $env:STEREO2SPATIAL_STORE_SCREENSHOTS_OUTPUT_DIR = $previousOutputDir
    $env:STEREO2SPATIAL_STORE_SCREENSHOTS_WIDTH = $previousWidth
    $env:STEREO2SPATIAL_STORE_SCREENSHOTS_HEIGHT = $previousHeight
    $env:STEREO2SPATIAL_STORE_SCREENSHOTS_SECTIONS = $previousSections
    $env:STEREO2SPATIAL_TEST_APP_USER_MODEL_ID = $previousAppUserModelId
}

Write-Host ""
Write-Host "Store screenshots captured successfully."
Write-Host "Output root: $resolvedOutputRoot"
