[CmdletBinding()]
param(
    [string]$MsBuildPath,
    [string]$Platform = "x64",
    [string]$Configuration = "Automation"
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

function Resolve-RepoRoot {
    return (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
}

function Resolve-MSBuildPath {
    param([string]$PreferredPath)

    if (-not [string]::IsNullOrWhiteSpace($PreferredPath)) {
        if (-not (Test-Path -LiteralPath $PreferredPath)) {
            throw "MSBuild not found at '$PreferredPath'."
        }

        return $PreferredPath
    }

    $command = Get-Command msbuild.exe -ErrorAction SilentlyContinue
    if ($command) {
        return $command.Source
    }

    $candidates = @(
        "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\amd64\MSBuild.exe",
        "C:\Program Files\Microsoft Visual Studio\18\Professional\MSBuild\Current\Bin\amd64\MSBuild.exe",
        "C:\Program Files\Microsoft Visual Studio\18\Enterprise\MSBuild\Current\Bin\amd64\MSBuild.exe"
    )

    foreach ($candidate in $candidates) {
        if (Test-Path -LiteralPath $candidate) {
            return $candidate
        }
    }

    throw "MSBuild.exe not found. Pass -MsBuildPath explicitly."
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

function Remove-BuildIntermediates {
    param([string[]]$Paths)

    foreach ($path in $Paths) {
        if ([string]::IsNullOrWhiteSpace($path)) {
            continue
        }

        if (Test-Path -LiteralPath $path) {
            Remove-Item -LiteralPath $path -Force
        }
    }
}

function Invoke-MSBuildWithRetry {
    param(
        [string]$ProjectPath,
        [string]$MsBuildPath,
        [string]$Configuration,
        [string]$Platform,
        [string[]]$RetryCleanupPaths = @(),
        [string]$FailureMessage
    )

    $defaultArgs = @(
        $ProjectPath,
        "/p:Configuration=$Configuration",
        "/p:Platform=$Platform",
        "/v:minimal"
    )

    & $MsBuildPath @defaultArgs
    if ($LASTEXITCODE -eq 0) {
        return
    }

    Write-Warning "Default MSBuild invocation failed for '$ProjectPath'. Retrying with serialized compiler settings."
    Remove-BuildIntermediates -Paths $RetryCleanupPaths

    $retryArgs = @(
        $ProjectPath,
        "/p:Configuration=$Configuration",
        "/p:Platform=$Platform",
        "/p:CL_MPCount=1",
        "/p:UseMultiToolTask=false",
        "/p:MultiProcessorCompilation=false",
        "/m:1",
        "/v:minimal"
    )

    & $MsBuildPath @retryArgs
    if ($LASTEXITCODE -ne 0) {
        throw $FailureMessage
    }
}

function Register-RepoLooseFilePackage {
    param([string]$ManifestPath)

    if (-not (Test-Path -LiteralPath $ManifestPath)) {
        throw "Registered manifest not found at '$ManifestPath'."
    }

    $targetInstallLocation = Normalize-PathString (Split-Path -Path $ManifestPath -Parent)
    $installedPackage = Get-AppxPackage -ErrorAction SilentlyContinue |
        Where-Object { (Normalize-PathString $_.InstallLocation) -eq $targetInstallLocation } |
        Select-Object -First 1
    if ($installedPackage) {
        Remove-AppxPackage -Package $installedPackage.PackageFullName
    }

    Add-AppxPackage -Register $ManifestPath -ForceApplicationShutdown
}

$repoRoot = Resolve-RepoRoot
$msbuild = Resolve-MSBuildPath -PreferredPath $MsBuildPath

$appProjectPath = Join-Path $repoRoot "Stereo2Spatial\Stereo2Spatial\Stereo2Spatial.vcxproj"
$packagedUiTestProjectPath = Join-Path $repoRoot "Stereo2Spatial\Stereo2Spatial.PackagedUITests\Stereo2Spatial.PackagedUITests.vcxproj"
$uiAutomationManifestPath = Join-Path $repoRoot "Stereo2Spatial\x64\$Configuration\AppxManifest.xml"
$packagedUiTestsAssemblyPath = Join-Path $repoRoot "Stereo2Spatial\x64\$Configuration\PackagedUITests\Stereo2Spatial.PackagedUITests.dll"
$appBuildObjRoot = Join-Path $repoRoot "Stereo2Spatial\x64\$Configuration\obj"
$automationBuildRetryCleanupPaths = @(
    (Join-Path $appBuildObjRoot "vc145.pdb")
    (Join-Path $appBuildObjRoot "vc145.idb")
)

Write-Host "Stereo2Spatial packaged UI automation prep"
Write-Host "Repo root: $repoRoot"
Write-Host "MSBuild: $msbuild"
Write-Host "Config/platform: $Configuration | $Platform"

Write-Host ""
Write-Host "==> Build automation app"
Invoke-MSBuildWithRetry `
    -ProjectPath $appProjectPath `
    -MsBuildPath $msbuild `
    -Configuration $Configuration `
    -Platform $Platform `
    -RetryCleanupPaths $automationBuildRetryCleanupPaths `
    -FailureMessage "Automation app build failed."

Write-Host ""
Write-Host "==> Build packaged UI test project"
Invoke-MSBuildWithRetry `
    -ProjectPath $packagedUiTestProjectPath `
    -MsBuildPath $msbuild `
    -Configuration $Configuration `
    -Platform $Platform `
    -FailureMessage "Packaged UI test project build failed."

Write-Host ""
Write-Host "==> Register automation package"
Register-RepoLooseFilePackage -ManifestPath $uiAutomationManifestPath

if (-not (Test-Path -LiteralPath $packagedUiTestsAssemblyPath)) {
    throw "Packaged UI test assembly not found at '$packagedUiTestsAssemblyPath'."
}

Write-Host ""
Write-Host "Prepared packaged UI automation build and registration."
Write-Host "Run a specific packaged UI test with:"
Write-Host "  vstest.console.exe `"$packagedUiTestsAssemblyPath`" /Platform:$Platform /TestCaseFilter:'FullyQualifiedName~YourTestName'"
