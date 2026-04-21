param(
    [Parameter(Mandatory = $true)]
    [string]$ModelBundlePath,
    [string]$MsBuildPath = "",
    [string]$VsTestPath = "",
    [string]$DumpbinPath = "",
    [string]$Platform = "x64",
    [string]$AppConfiguration = "Release",
    [string]$PackagedUiTestsConfiguration = "Automation",
    [int]$GenerationTimeoutSeconds = 900,
    [switch]$SkipReleaseGate
)

$ErrorActionPreference = "Stop"

. (Join-Path $PSScriptRoot "AppPackageMetadata.ps1")

function Resolve-RepoRoot {
    if (-not $PSScriptRoot) {
        throw "PSScriptRoot is not available."
    }

    return (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
}

function Resolve-VsTestPath {
    param([string]$PreferredPath)

    if ($PreferredPath -and (Test-Path -LiteralPath $PreferredPath)) {
        return (Resolve-Path -LiteralPath $PreferredPath).Path
    }

    $command = Get-Command vstest.console.exe -ErrorAction SilentlyContinue
    if ($command) {
        return $command.Source
    }

    $candidatePaths = @(
        "C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\TestWindow\vstest.console.exe",
        "C:\Program Files\Microsoft Visual Studio\18\Professional\Common7\IDE\CommonExtensions\Microsoft\TestWindow\vstest.console.exe",
        "C:\Program Files\Microsoft Visual Studio\18\Enterprise\Common7\IDE\CommonExtensions\Microsoft\TestWindow\vstest.console.exe",
        "C:\Program Files\Microsoft Visual Studio\17\Community\Common7\IDE\CommonExtensions\Microsoft\TestWindow\vstest.console.exe",
        "C:\Program Files\Microsoft Visual Studio\17\Professional\Common7\IDE\CommonExtensions\Microsoft\TestWindow\vstest.console.exe",
        "C:\Program Files\Microsoft Visual Studio\17\Enterprise\Common7\IDE\CommonExtensions\Microsoft\TestWindow\vstest.console.exe",
        "C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\Extensions\TestPlatform\vstest.console.exe",
        "C:\Program Files\Microsoft Visual Studio\17\Community\Common7\IDE\Extensions\TestPlatform\vstest.console.exe"
    )

    foreach ($candidatePath in $candidatePaths) {
        if (Test-Path -LiteralPath $candidatePath) {
            return $candidatePath
        }
    }

    throw "vstest.console.exe not found. Pass -VsTestPath explicitly."
}

function Invoke-Step {
    param(
        [string]$Title,
        [scriptblock]$Action
    )

    Write-Host ""
    Write-Host "==> $Title"
    & $Action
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

function Get-AppxManifestIdentity {
    param([string]$ManifestPath)

    if (-not (Test-Path -LiteralPath $ManifestPath)) {
        throw "Registered manifest not found at '$ManifestPath'."
    }

    [xml]$manifest = Get-Content -LiteralPath $ManifestPath
    $namespaceManager = New-Object System.Xml.XmlNamespaceManager($manifest.NameTable)
    $namespaceManager.AddNamespace("appx", "http://schemas.microsoft.com/appx/manifest/foundation/windows10")
    $identity = $manifest.SelectSingleNode("/appx:Package/appx:Identity", $namespaceManager)
    if (-not $identity) {
        throw "Package identity was not found in '$ManifestPath'."
    }

    return [pscustomobject]@{
        Name = $identity.Name
        Publisher = $identity.Publisher
    }
}

function Register-RepoLooseFilePackage {
    param(
        [Parameter(Mandatory = $true)]
        [string]$ManifestPath
    )

    if (-not (Test-Path -LiteralPath $ManifestPath)) {
        throw "Registered manifest not found at '$ManifestPath'."
    }

    $targetInstallLocation = Normalize-PathString (Split-Path -Path $ManifestPath -Parent)
    $expectedIdentity = Get-AppxManifestIdentity -ManifestPath $ManifestPath

    $installedPackages = @(Get-AppxPackage -ErrorAction SilentlyContinue | Where-Object {
            (Normalize-PathString $_.InstallLocation) -eq $targetInstallLocation
        })
    $installedPackage = $installedPackages | Where-Object { $_.Name -eq $expectedIdentity.Name } | Select-Object -First 1
    if ($installedPackage) {
        return $false
    }

    $stalePackage = $installedPackages | Select-Object -First 1
    if ($stalePackage) {
        Remove-AppxPackage -Package $stalePackage.PackageFullName
    }

    Add-AppxPackage -Register $ManifestPath -ForceApplicationShutdown
    return $true
}

function Cleanup-RepoLooseFilePackage {
    param(
        [Parameter(Mandatory = $true)]
        [string]$ManifestPath
    )

    if (-not (Test-Path -LiteralPath $ManifestPath)) {
        return
    }

    $targetInstallLocation = Normalize-PathString (Split-Path -Path $ManifestPath -Parent)
    $expectedIdentity = Get-AppxManifestIdentity -ManifestPath $ManifestPath
    $installedPackage = Get-AppxPackage -ErrorAction SilentlyContinue |
        Where-Object {
            (Normalize-PathString $_.InstallLocation) -eq $targetInstallLocation -and
            $_.Name -eq $expectedIdentity.Name
        } |
        Select-Object -First 1
    if (-not $installedPackage) {
        return
    }

    Remove-AppxPackage -Package $installedPackage.PackageFullName
}

function Resolve-RepoLooseFilePackageFamilyName {
    param(
        [Parameter(Mandatory = $true)]
        [string]$ManifestPath
    )

    if (-not (Test-Path -LiteralPath $ManifestPath)) {
        throw "Registered manifest not found at '$ManifestPath'."
    }

    $targetInstallLocation = Normalize-PathString (Split-Path -Path $ManifestPath -Parent)
    $expectedIdentity = Get-AppxManifestIdentity -ManifestPath $ManifestPath
    $installedPackage = Get-AppxPackage -ErrorAction SilentlyContinue |
        Where-Object {
            (Normalize-PathString $_.InstallLocation) -eq $targetInstallLocation -and
            $_.Name -eq $expectedIdentity.Name
        } |
        Select-Object -First 1
    if (-not $installedPackage) {
        throw "No registered loose-file package was found for '$ManifestPath'."
    }

    return $installedPackage.PackageFamilyName
}

if ($GenerationTimeoutSeconds -le 0) {
    throw "GenerationTimeoutSeconds must be positive."
}

$repoRoot = Resolve-RepoRoot
$vstest = Resolve-VsTestPath -PreferredPath $VsTestPath
$releaseGatePath = Join-Path $repoRoot "Scripts\Windows\RunReleaseGate.ps1"
$releaseBuildLayout = Get-AppBuildLayout `
    -RepoRoot $repoRoot `
    -Platform $Platform `
    -Configuration $AppConfiguration `
    -PackageIdentityChannel "Store"
$releaseManifestPath = $releaseBuildLayout.ManifestPath
$packagedUiTestsAssemblyPath = Join-Path $repoRoot "Stereo2Spatial\$Platform\$PackagedUiTestsConfiguration\PackagedUITests\Stereo2Spatial.PackagedUITests.dll"
$summary = [System.Collections.Generic.List[string]]::new()
$script:releaseRegistrationOwned = $false

if (-not (Test-Path -LiteralPath $ModelBundlePath -PathType Container)) {
    throw "Model bundle path '$ModelBundlePath' does not exist or is not a directory."
}

$resolvedModelBundlePath = (Resolve-Path -LiteralPath $ModelBundlePath).Path

if (-not $SkipReleaseGate) {
    Invoke-Step -Title "Run release gate with packaged Store real-generation validation" -Action {
        $arguments = @(
            "-ExecutionPolicy", "Bypass",
            "-File", $releaseGatePath,
            "-RealGenerationModelBundlePath", $resolvedModelBundlePath,
            "-RealGenerationTimeoutSeconds", $GenerationTimeoutSeconds
        )

        if (-not [string]::IsNullOrWhiteSpace($MsBuildPath)) {
            $arguments += @("-MsBuildPath", $MsBuildPath)
        }

        if (-not [string]::IsNullOrWhiteSpace($VsTestPath)) {
            $arguments += @("-VsTestPath", $VsTestPath)
        }

        if (-not [string]::IsNullOrWhiteSpace($DumpbinPath)) {
            $arguments += @("-DumpbinPath", $DumpbinPath)
        }

        & powershell @arguments
        if ($LASTEXITCODE -ne 0) {
            throw "Release gate with packaged Store real-generation validation failed."
        }

        $summary.Add("Release gate with packaged Store real-generation validation passed.")
    }
}
else {
    if (-not (Test-Path -LiteralPath $packagedUiTestsAssemblyPath)) {
        throw "Packaged UI test assembly not found at '$packagedUiTestsAssemblyPath'. Run the release gate first."
    }

    Invoke-Step -Title "Register packaged Store app" -Action {
        $script:releaseRegistrationOwned = Register-RepoLooseFilePackage `
            -ManifestPath $releaseManifestPath
        if ($script:releaseRegistrationOwned) {
            $summary.Add("Packaged Store app registration passed.")
        }
        else {
            $summary.Add("Packaged Store app registration skipped (current loose-file Store package already registered).")
        }
    }

    $packageFamilyName = Resolve-RepoLooseFilePackageFamilyName -ManifestPath $releaseManifestPath
    $previousAppUserModelId = $env:STEREO2SPATIAL_TEST_APP_USER_MODEL_ID
    $previousModelBundlePath = $env:STEREO2SPATIAL_REAL_MODEL_BUNDLE
    $previousTimeout = $env:STEREO2SPATIAL_REAL_GENERATION_TIMEOUT_SECONDS

    try {
        $env:STEREO2SPATIAL_TEST_APP_USER_MODEL_ID = "$packageFamilyName!App"
        $env:STEREO2SPATIAL_REAL_MODEL_BUNDLE = $resolvedModelBundlePath
        $env:STEREO2SPATIAL_REAL_GENERATION_TIMEOUT_SECONDS = $GenerationTimeoutSeconds.ToString()

        Invoke-Step -Title "Run packaged Store real-generation validation" -Action {
            & $vstest `
                $packagedUiTestsAssemblyPath `
                /Platform:$Platform `
                /Tests:LibraryRealGenerationCompletesThroughPackagedShell
            if ($LASTEXITCODE -ne 0) {
                throw "Packaged Store real-generation validation failed."
            }

            $summary.Add("Packaged Store real-generation validation passed.")
        }
    }
    finally {
        if ([string]::IsNullOrWhiteSpace($previousAppUserModelId)) {
            Remove-Item Env:STEREO2SPATIAL_TEST_APP_USER_MODEL_ID -ErrorAction SilentlyContinue
        }
        else {
            $env:STEREO2SPATIAL_TEST_APP_USER_MODEL_ID = $previousAppUserModelId
        }

        if ([string]::IsNullOrWhiteSpace($previousModelBundlePath)) {
            Remove-Item Env:STEREO2SPATIAL_REAL_MODEL_BUNDLE -ErrorAction SilentlyContinue
        }
        else {
            $env:STEREO2SPATIAL_REAL_MODEL_BUNDLE = $previousModelBundlePath
        }

        if ([string]::IsNullOrWhiteSpace($previousTimeout)) {
            Remove-Item Env:STEREO2SPATIAL_REAL_GENERATION_TIMEOUT_SECONDS -ErrorAction SilentlyContinue
        }
        else {
            $env:STEREO2SPATIAL_REAL_GENERATION_TIMEOUT_SECONDS = $previousTimeout
        }

        if ($script:releaseRegistrationOwned) {
            Invoke-Step -Title "Cleanup Store package registration" -Action {
                Cleanup-RepoLooseFilePackage `
                    -ManifestPath $releaseManifestPath
                $summary.Add("Packaged Store app cleanup removed the Store package registration.")
            }
        }
    }
}

$summary.Add("Model bundle: $resolvedModelBundlePath")
$summary.Add("Timeout seconds: $GenerationTimeoutSeconds")

Write-Host ""
Write-Host "Packaged real-generation validation complete."
Write-Host "Summary:"
$summary | ForEach-Object { Write-Host " - $_" }
