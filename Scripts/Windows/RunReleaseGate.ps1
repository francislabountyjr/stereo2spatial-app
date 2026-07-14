param(
    [string]$MsBuildPath = "",
    [string]$VsTestPath = "",
    [string]$DumpbinPath = "",
    [string]$ClangFormatPath = "",
    [string]$Platform = "x64",
    [string]$AppConfiguration = "Release",
    [string]$DeterministicTestsConfiguration = "Release",
    [string]$PackagedUiTestsConfiguration = "Automation",
    [string]$TestCaseFilter = "FullyQualifiedName!~LibraryRealGenerationCompletesThroughPackagedShell&TestCategory!=ManualStoreAssets",
    [string]$RealGenerationModelBundlePath = "",
    [int]$RealGenerationTimeoutSeconds = 900,
    [switch]$SkipRegister,
    [switch]$SkipStartupBudgetCheck,
    [switch]$SkipDependencyAudit
)

$ErrorActionPreference = "Stop"

. (Join-Path $PSScriptRoot "AppPackageMetadata.ps1")
. (Join-Path $PSScriptRoot "AppProcessOwnership.ps1")

function Resolve-RepoRoot {
    $scriptRoot = $PSScriptRoot
    if (-not $scriptRoot) {
        throw "PSScriptRoot is not available."
    }
    return (Resolve-Path (Join-Path $scriptRoot "..\\..")).Path
}

function Resolve-MSBuildPath {
    param([string]$PreferredPath)

    if ($PreferredPath -and (Test-Path -LiteralPath $PreferredPath)) {
        return (Resolve-Path -LiteralPath $PreferredPath).Path
    }

    $command = Get-Command MSBuild.exe -ErrorAction SilentlyContinue
    if ($command) {
        return $command.Source
    }

    $candidatePaths = @(
        "C:\\Program Files\\Microsoft Visual Studio\\18\\Community\\MSBuild\\Current\\Bin\\amd64\\MSBuild.exe",
        "C:\\Program Files\\Microsoft Visual Studio\\18\\Professional\\MSBuild\\Current\\Bin\\amd64\\MSBuild.exe",
        "C:\\Program Files\\Microsoft Visual Studio\\18\\Enterprise\\MSBuild\\Current\\Bin\\amd64\\MSBuild.exe",
        "C:\\Program Files\\Microsoft Visual Studio\\17\\Community\\MSBuild\\Current\\Bin\\amd64\\MSBuild.exe",
        "C:\\Program Files\\Microsoft Visual Studio\\17\\Professional\\MSBuild\\Current\\Bin\\amd64\\MSBuild.exe",
        "C:\\Program Files\\Microsoft Visual Studio\\17\\Enterprise\\MSBuild\\Current\\Bin\\amd64\\MSBuild.exe"
    )

    foreach ($candidatePath in $candidatePaths) {
        if (Test-Path -LiteralPath $candidatePath) {
            return $candidatePath
        }
    }

    throw "MSBuild.exe not found. Pass -MsBuildPath explicitly."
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
        "C:\\Program Files\\Microsoft Visual Studio\\18\\Community\\Common7\\IDE\\CommonExtensions\\Microsoft\\TestWindow\\vstest.console.exe",
        "C:\\Program Files\\Microsoft Visual Studio\\18\\Professional\\Common7\\IDE\\CommonExtensions\\Microsoft\\TestWindow\\vstest.console.exe",
        "C:\\Program Files\\Microsoft Visual Studio\\18\\Enterprise\\Common7\\IDE\\CommonExtensions\\Microsoft\\TestWindow\\vstest.console.exe",
        "C:\\Program Files\\Microsoft Visual Studio\\17\\Community\\Common7\\IDE\\CommonExtensions\\Microsoft\\TestWindow\\vstest.console.exe",
        "C:\\Program Files\\Microsoft Visual Studio\\17\\Professional\\Common7\\IDE\\CommonExtensions\\Microsoft\\TestWindow\\vstest.console.exe",
        "C:\\Program Files\\Microsoft Visual Studio\\17\\Enterprise\\Common7\\IDE\\CommonExtensions\\Microsoft\\TestWindow\\vstest.console.exe",
        "C:\\Program Files\\Microsoft Visual Studio\\18\\Community\\Common7\\IDE\\Extensions\\TestPlatform\\vstest.console.exe",
        "C:\\Program Files\\Microsoft Visual Studio\\17\\Community\\Common7\\IDE\\Extensions\\TestPlatform\\vstest.console.exe"
    )

    foreach ($candidatePath in $candidatePaths) {
        if (Test-Path -LiteralPath $candidatePath) {
            return $candidatePath
        }
    }

    throw "vstest.console.exe not found. Pass -VsTestPath explicitly."
}

function Remove-BuildIntermediates {
    param([string[]]$Paths)

    foreach ($path in $Paths) {
        if ([string]::IsNullOrWhiteSpace($path)) {
            continue
        }

        if (Test-Path -LiteralPath $path) {
            Remove-Item -LiteralPath $path -Force -ErrorAction SilentlyContinue
        }
    }
}

function Invoke-MSBuildWithRetry {
    param(
        [string]$ProjectPath,
        [string]$MsBuildPath,
        [string[]]$Arguments = @(),
        [string[]]$RetryCleanupPaths = @(),
        [string]$FailureMessage
    )

    $defaultArgs = @($ProjectPath) + $Arguments + @("/v:minimal")

    & $MsBuildPath @defaultArgs
    if ($LASTEXITCODE -eq 0) {
        return
    }

    Write-Warning "Default MSBuild invocation failed for '$ProjectPath'. Retrying with serialized compiler settings."
    Remove-BuildIntermediates -Paths $RetryCleanupPaths

    $retryArgs = @($ProjectPath) + $Arguments + @(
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

function Invoke-Step {
    param(
        [string]$Title,
        [scriptblock]$Action
    )

    Write-Host ""
    Write-Host "==> $Title"
    & $Action
}

function Register-RepoLooseFilePackage {
    param(
        [string]$ManifestPath,
        [System.Collections.Generic.List[string]]$Summary,
        [string]$SuccessSummary,
        [string]$RefreshSummary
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
    $stalePackage = $installedPackages | Select-Object -First 1
    if ($stalePackage) {
        Remove-AppxPackage -Package $stalePackage.PackageFullName
    }

    Add-AppxPackage -Register $ManifestPath -ForceApplicationShutdown
    if ($installedPackage) {
        $Summary.Add($RefreshSummary)
    }
    else {
        $Summary.Add($SuccessSummary)
    }

    return $true
}

function Cleanup-RepoLooseFilePackage {
    param(
        [string]$ExpectedInstallLocation,
        [System.Collections.Generic.List[string]]$Summary,
        [string]$SuccessSummary,
        [string]$SkipSummary
    )

    $targetInstallLocation = Normalize-PathString $ExpectedInstallLocation
    $expectedIdentity = Get-AppxManifestIdentity -ManifestPath (Join-Path $ExpectedInstallLocation "AppxManifest.xml")
    $installedPackage = Get-AppxPackage -ErrorAction SilentlyContinue |
        Where-Object {
            (Normalize-PathString $_.InstallLocation) -eq $targetInstallLocation -and
            $_.Name -eq $expectedIdentity.Name
        } |
        Select-Object -First 1
    if (-not $installedPackage) {
        $Summary.Add($SkipSummary)
        return
    }

    Remove-AppxPackage -Package $installedPackage.PackageFullName
    $Summary.Add($SuccessSummary)
}

function Resolve-RepoLooseFilePackageFamilyName {
    param([string]$ManifestPath)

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

function Invoke-PackagedStoreSmokeTest {
    param(
        [string]$VsTestPath,
        [string]$PackagedUiTestsAssemblyPath,
        [string]$Platform,
        [string]$PackageFamilyName,
        [string]$ArtifactDirectory,
        [string]$LogPrefix
    )

    New-Item -ItemType Directory -Path $ArtifactDirectory -Force | Out-Null

    $trxPath = Join-Path $ArtifactDirectory ($LogPrefix + ".trx")
    $diagPath = Join-Path $ArtifactDirectory ($LogPrefix + ".diag.log")
    Remove-Item -LiteralPath $trxPath -Force -ErrorAction SilentlyContinue
    Remove-Item -LiteralPath $diagPath -Force -ErrorAction SilentlyContinue

    $previousAppUserModelId = $env:STEREO2SPATIAL_TEST_APP_USER_MODEL_ID
    try {
        $env:STEREO2SPATIAL_TEST_APP_USER_MODEL_ID = "$PackageFamilyName!App"
        & $VsTestPath `
            $PackagedUiTestsAssemblyPath `
            "/Platform:$Platform" `
            "/TestCaseFilter:FullyQualifiedName~RegisteredPackagedAppLaunchesShellWindow" `
            "/Logger:trx;LogFileName=$trxPath" `
            "/Diag:$diagPath"

        return [pscustomobject]@{
            ExitCode = $LASTEXITCODE
            TrxPath = $trxPath
            DiagPath = $diagPath
        }
    }
    finally {
        if ([string]::IsNullOrWhiteSpace($previousAppUserModelId)) {
            Remove-Item Env:STEREO2SPATIAL_TEST_APP_USER_MODEL_ID -ErrorAction SilentlyContinue
        }
        else {
            $env:STEREO2SPATIAL_TEST_APP_USER_MODEL_ID = $previousAppUserModelId
        }
    }
}

if (-not [string]::IsNullOrWhiteSpace($RealGenerationModelBundlePath) -and $RealGenerationTimeoutSeconds -le 0) {
    throw "RealGenerationTimeoutSeconds must be positive when RealGenerationModelBundlePath is provided."
}

$repoRoot = Resolve-RepoRoot
$msbuild = Resolve-MSBuildPath -PreferredPath $MsBuildPath
$vstest = Resolve-VsTestPath -PreferredPath $VsTestPath
$appMetadata = Get-AppPackageMetadata -RepoRoot $repoRoot -ManifestRelativePath "Stereo2Spatial\Stereo2Spatial\Package.CI.appxmanifest"
$releaseBuildLayout = Get-AppBuildLayout `
    -RepoRoot $repoRoot `
    -Platform $Platform `
    -Configuration $AppConfiguration `
    -PackageIdentityChannel "CI"

$solutionPath = Join-Path $repoRoot "Stereo2Spatial\\Stereo2Spatial.sln"
$appProjectPath = Join-Path $repoRoot "Stereo2Spatial\\Stereo2Spatial\\Stereo2Spatial.vcxproj"
$deterministicTestProjectPath = Join-Path $repoRoot "Stereo2Spatial\\Stereo2Spatial.Tests\\Stereo2Spatial.Tests.vcxproj"
$packagedUiTestProjectPath = Join-Path $repoRoot "Stereo2Spatial\\Stereo2Spatial.PackagedUITests\\Stereo2Spatial.PackagedUITests.vcxproj"
$cppFormatPath = Join-Path $repoRoot "Scripts\\Windows\\CheckNativeFormat.ps1"
$releaseManifestPath = $releaseBuildLayout.ManifestPath
$uiAutomationManifestPath = Join-Path $repoRoot "Stereo2Spatial\\x64\\$PackagedUiTestsConfiguration\\AppxManifest.xml"
$releaseInstallLocation = Split-Path -Path $releaseManifestPath -Parent
$automationInstallLocation = Split-Path -Path $uiAutomationManifestPath -Parent
$deterministicTestsAssemblyPath = Join-Path $repoRoot "Stereo2Spatial\\x64\\$DeterministicTestsConfiguration\\Tests\\Stereo2Spatial.Tests.dll"
$packagedUiTestsAssemblyPath = Join-Path $repoRoot "Stereo2Spatial\\x64\\$PackagedUiTestsConfiguration\\PackagedUITests\\Stereo2Spatial.PackagedUITests.dll"
$storeArtifactTestsPath = Join-Path $repoRoot "Scripts\\Windows\\TestStoreSubmissionArtifacts.ps1"
$dependencyAuditPath = Join-Path $repoRoot "Scripts\\Windows\\AuditPackagedDependencies.ps1"
$startupCheckpointPath = Join-Path $repoRoot "Scripts\\Windows\\SummarizeStartupCheckpoints.ps1"
$startupCheckpointOutputPath = Join-Path $repoRoot ".artifacts\\release\\startup_checkpoints_automation.json"
$appBuildObjRoot = Join-Path $releaseBuildLayout.BuildRoot "obj"
$deterministicTestBuildObjRoot = Join-Path $repoRoot "Stereo2Spatial\\$Platform\\$DeterministicTestsConfiguration\\obj"
$packagedUiTestBuildObjRoot = Join-Path $repoRoot "Stereo2Spatial\\$Platform\\$PackagedUiTestsConfiguration\\obj"
$appBuildRetryCleanupPaths = @(
    (Join-Path $appBuildObjRoot "pch.pch")
    (Join-Path $appBuildObjRoot "vc145.pdb")
    (Join-Path $appBuildObjRoot "vc145.idb")
)
$deterministicTestBuildRetryCleanupPaths = @(
    (Join-Path $deterministicTestBuildObjRoot "pch.pch")
    (Join-Path $deterministicTestBuildObjRoot "vc145.pdb")
    (Join-Path $deterministicTestBuildObjRoot "vc145.idb")
)
$packagedUiTestBuildRetryCleanupPaths = @(
    (Join-Path $packagedUiTestBuildObjRoot "pch.pch")
    (Join-Path $packagedUiTestBuildObjRoot "vc145.pdb")
    (Join-Path $packagedUiTestBuildObjRoot "vc145.idb")
)

$summary = [System.Collections.Generic.List[string]]::new()
$startedAt = Get-Date
$script:automationRegistrationOwned = $false
$script:releaseRegistrationOwned = $false

Write-Host "Stereo2Spatial release gate"
Write-Host "Repo root: $repoRoot"
Write-Host "MSBuild: $msbuild"
Write-Host "VSTest: $vstest"
Write-Host "App config/platform: $AppConfiguration | $Platform"
Write-Host "Deterministic tests config/platform: $DeterministicTestsConfiguration | $Platform"
Write-Host "Packaged UI tests config/platform: $PackagedUiTestsConfiguration | $Platform"
Write-Host "CI build root: $($releaseBuildLayout.BuildRoot)"
try {
    Invoke-Step -Title "Check C++ formatting" -Action {
        $cppFormatArguments = @(
            "-ExecutionPolicy", "Bypass",
            "-File", $cppFormatPath,
            "-RepoRoot", $repoRoot
        )

        if (-not [string]::IsNullOrWhiteSpace($ClangFormatPath)) {
            $cppFormatArguments += @("-ClangFormatPath", $ClangFormatPath)
        }

        & powershell @cppFormatArguments
        if ($LASTEXITCODE -ne 0) {
            throw "C++ formatting check failed."
        }

        $summary.Add("C++ formatting check passed.")
    }

    Invoke-Step -Title "Test Store submission artifact validation" -Action {
        & powershell -ExecutionPolicy Bypass -File $storeArtifactTestsPath
        if ($LASTEXITCODE -ne 0) {
            throw "Store submission artifact validation tests failed."
        }
        $summary.Add("Store submission artifact validation tests passed.")
    }

    Invoke-Step -Title "Restore solution dependencies" -Action {
        & $msbuild $solutionPath /t:Restore /p:RestorePackagesConfig=true /v:minimal
        if ($LASTEXITCODE -ne 0) {
            throw "Solution restore failed."
        }
        $summary.Add("Solution restore passed.")
    }

    Invoke-Step -Title "Ensure packaged app is not already running before build" -Action {
        Stop-AppProcessFamilies `
            -ExecutableName $appMetadata.ExecutableName `
            -ExpectedInstallLocations @($releaseInstallLocation, $automationInstallLocation) `
            -Reason "packaged app build"
    }

    Invoke-Step -Title "Build packaged app" -Action {
        Invoke-MSBuildWithRetry `
            -ProjectPath $appProjectPath `
            -MsBuildPath $msbuild `
            -Arguments @(
            "/t:Rebuild",
            "/p:Configuration=$AppConfiguration",
            "/p:Platform=$Platform",
            "/p:PackageIdentityChannel=CI",
            "/p:CL_MPCount=1",
            "/p:UseMultiToolTask=false",
            "/p:MultiProcessorCompilation=false",
            "/m:1") `
            -RetryCleanupPaths $appBuildRetryCleanupPaths `
            -FailureMessage "Packaged app build failed."

        $generatedAppMetadata = Get-AppPackageMetadata `
            -RepoRoot $repoRoot `
            -ManifestRelativePath $releaseManifestPath
        Confirm-AppPackageMetadata `
            -Metadata $generatedAppMetadata `
            -ExpectedIdentityName $appMetadata.IdentityName `
            -ExpectedPublisher $appMetadata.Publisher `
            -ExpectedVersion $appMetadata.Version `
            -ExpectedProcessorArchitecture $Platform

        $summary.Add("Packaged app build passed.")
    }

    Invoke-Step -Title "Build deterministic test project" -Action {
        Invoke-MSBuildWithRetry `
            -ProjectPath $deterministicTestProjectPath `
            -MsBuildPath $msbuild `
            -Arguments @(
            "/t:Rebuild",
            "/p:Configuration=$DeterministicTestsConfiguration",
            "/p:Platform=$Platform",
            "/p:PackageIdentityChannel=CI",
            "/p:BuildProjectReferences=false",
            "/p:CL_MPCount=1",
            "/p:UseMultiToolTask=false",
            "/p:MultiProcessorCompilation=false",
            "/m:1"
        ) `
            -RetryCleanupPaths $deterministicTestBuildRetryCleanupPaths `
            -FailureMessage "Deterministic test project build failed."
        $summary.Add("Deterministic test project build passed.")
    }

    Invoke-Step -Title "Build packaged UI test project" -Action {
        Invoke-MSBuildWithRetry `
            -ProjectPath $packagedUiTestProjectPath `
            -MsBuildPath $msbuild `
            -Arguments @(
            "/t:Rebuild",
            "/p:Configuration=$PackagedUiTestsConfiguration",
            "/p:Platform=$Platform",
            "/p:BuildProjectReferences=false",
            "/p:CL_MPCount=1",
            "/p:UseMultiToolTask=false",
            "/p:MultiProcessorCompilation=false",
            "/m:1"
        ) `
            -RetryCleanupPaths $packagedUiTestBuildRetryCleanupPaths `
            -FailureMessage "Packaged UI test project build failed."
        $summary.Add("Packaged UI test project build passed.")
    }

    if (-not $SkipRegister) {
        Invoke-Step -Title "Ensure packaged app is not already running before release smoke test" -Action {
            Stop-AppProcessFamily `
                -ExecutableName $appMetadata.ExecutableName `
                -ExpectedInstallLocation $releaseInstallLocation `
                -Reason "release smoke test"
        }

        Invoke-Step -Title "Register packaged CI app for release smoke test" -Action {
            $script:releaseRegistrationOwned = Register-RepoLooseFilePackage `
                -ManifestPath $releaseManifestPath `
                -Summary $summary `
                -SuccessSummary "Packaged CI app registration for release smoke test passed." `
                -RefreshSummary "Packaged CI app registration for release smoke test refreshed the existing loose-file CI package registration."
        }
    }

    Invoke-Step -Title "Run packaged release smoke test" -Action {
        if (-not (Test-Path -LiteralPath $packagedUiTestsAssemblyPath)) {
            throw "Packaged UI test assembly not found at '$packagedUiTestsAssemblyPath'."
        }

        $packageFamilyName = Resolve-RepoLooseFilePackageFamilyName -ManifestPath $releaseManifestPath
        $artifactDirectory = Join-Path $repoRoot ".artifacts\\release"
        $smokeTestResult = Invoke-PackagedStoreSmokeTest `
            -VsTestPath $vstest `
            -PackagedUiTestsAssemblyPath $packagedUiTestsAssemblyPath `
            -Platform $Platform `
            -PackageFamilyName $packageFamilyName `
            -ArtifactDirectory $artifactDirectory `
            -LogPrefix "release_smoke_attempt1"
        $smokeRetried = $false

        if ($smokeTestResult.ExitCode -ne 0) {
            Write-Warning "Packaged release smoke test attempt 1 failed. Retrying once after resetting the packaged app state."

            Stop-AppProcessFamily `
                -ExecutableName $appMetadata.ExecutableName `
                -ExpectedInstallLocation $releaseInstallLocation `
                -Reason "release smoke test retry"

            if (-not $SkipRegister) {
                $retryRegistrationSummary = [System.Collections.Generic.List[string]]::new()
                $null = Register-RepoLooseFilePackage `
                    -ManifestPath $releaseManifestPath `
                    -Summary $retryRegistrationSummary `
                    -SuccessSummary "" `
                    -RefreshSummary ""
                $packageFamilyName = Resolve-RepoLooseFilePackageFamilyName -ManifestPath $releaseManifestPath
            }

            $smokeRetried = $true
            $smokeTestResult = Invoke-PackagedStoreSmokeTest `
                -VsTestPath $vstest `
                -PackagedUiTestsAssemblyPath $packagedUiTestsAssemblyPath `
                -Platform $Platform `
                -PackageFamilyName $packageFamilyName `
                -ArtifactDirectory $artifactDirectory `
                -LogPrefix "release_smoke_attempt2"
        }

        if ($smokeTestResult.ExitCode -ne 0) {
            throw "Packaged release smoke test failed. See '$($smokeTestResult.TrxPath)' and '$($smokeTestResult.DiagPath)'."
        }

        if ($smokeRetried) {
            $summary.Add("Packaged release smoke test passed after one retry.")
        }
        else {
            $summary.Add("Packaged release smoke test passed.")
        }
    }

    if (-not [string]::IsNullOrWhiteSpace($RealGenerationModelBundlePath)) {
        Invoke-Step -Title "Ensure packaged app is not already running before real-generation validation" -Action {
            Stop-AppProcessFamily `
                -ExecutableName $appMetadata.ExecutableName `
                -ExpectedInstallLocation $releaseInstallLocation `
                -Reason "real-generation validation"
        }

        Invoke-Step -Title "Run packaged real-generation validation" -Action {
            if (-not (Test-Path -LiteralPath $packagedUiTestsAssemblyPath)) {
                throw "Packaged UI test assembly not found at '$packagedUiTestsAssemblyPath'."
            }

            if (-not (Test-Path -LiteralPath $RealGenerationModelBundlePath -PathType Container)) {
                throw "Real generation model bundle path '$RealGenerationModelBundlePath' does not exist or is not a directory."
            }

            $resolvedModelBundlePath = (Resolve-Path -LiteralPath $RealGenerationModelBundlePath).Path
            $packageFamilyName = Resolve-RepoLooseFilePackageFamilyName -ManifestPath $releaseManifestPath
            $previousAppUserModelId = $env:STEREO2SPATIAL_TEST_APP_USER_MODEL_ID
            $previousModelBundlePath = $env:STEREO2SPATIAL_REAL_MODEL_BUNDLE
            $previousTimeout = $env:STEREO2SPATIAL_REAL_GENERATION_TIMEOUT_SECONDS

            try {
                $env:STEREO2SPATIAL_TEST_APP_USER_MODEL_ID = "$packageFamilyName!App"
                $env:STEREO2SPATIAL_REAL_MODEL_BUNDLE = $resolvedModelBundlePath
                $env:STEREO2SPATIAL_REAL_GENERATION_TIMEOUT_SECONDS = $RealGenerationTimeoutSeconds.ToString()

                & $vstest `
                    $packagedUiTestsAssemblyPath `
                    /Platform:$Platform `
                    /Tests:LibraryRealGenerationCompletesThroughPackagedShell
                if ($LASTEXITCODE -ne 0) {
                    throw "Packaged real-generation validation failed."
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
            }

            $summary.Add("Packaged real-generation validation passed.")
        }
    }

    if (-not $SkipRegister) {
        Invoke-Step -Title "Ensure packaged app is not already running before automation tests" -Action {
            Stop-AppProcessFamily `
                -ExecutableName $appMetadata.ExecutableName `
                -ExpectedInstallLocation $automationInstallLocation `
                -Reason "automation tests"
        }

        Invoke-Step -Title "Register packaged app for automation tests" -Action {
            $script:automationRegistrationOwned = Register-RepoLooseFilePackage `
                -ManifestPath $uiAutomationManifestPath `
                -Summary $summary `
                -SuccessSummary "Packaged app registration for automation tests passed." `
                -RefreshSummary "Packaged app registration for automation tests refreshed the existing loose-file package registration."
        }
    }

    if (-not $SkipStartupBudgetCheck) {
        Invoke-Step -Title "Ensure packaged app is not already running before startup budget check" -Action {
            Stop-AppProcessFamily `
                -ExecutableName $appMetadata.ExecutableName `
                -ExpectedInstallLocation $automationInstallLocation `
                -Reason "startup budget check"
        }

        Invoke-Step -Title "Run automation startup budget check" -Action {
            try {
                & powershell `
                    -ExecutionPolicy Bypass `
                    -File $startupCheckpointPath `
                    -Channel Automation `
                    -Launch `
                    -WarnIfFinalElapsedMsExceeds 3000 `
                    -FailIfFinalElapsedMsExceeds 5000 `
                    -OutputJsonPath $startupCheckpointOutputPath
                if ($LASTEXITCODE -ne 0) {
                    throw "Automation startup budget check failed."
                }
            }
            finally {
                Stop-AppProcessFamily `
                    -ExecutableName $appMetadata.ExecutableName `
                    -ExpectedInstallLocation $automationInstallLocation `
                    -Reason "startup budget check cleanup"
            }

            $summary.Add("Automation startup budget check passed.")
        }
    }

    Invoke-Step -Title "Run deterministic C++ tests" -Action {
        if (-not (Test-Path -LiteralPath $deterministicTestsAssemblyPath)) {
            throw "Deterministic test assembly not found at '$deterministicTestsAssemblyPath'."
        }

        & $vstest $deterministicTestsAssemblyPath /Platform:$Platform
        if ($LASTEXITCODE -ne 0) {
            throw "Deterministic C++ tests failed."
        }
        $summary.Add("Deterministic C++ tests passed.")
    }

    Invoke-Step -Title "Run packaged UI automation tests" -Action {
        if (-not (Test-Path -LiteralPath $packagedUiTestsAssemblyPath)) {
            throw "Packaged UI test assembly not found at '$packagedUiTestsAssemblyPath'."
        }

        $vstestArguments = @(
            $packagedUiTestsAssemblyPath,
            "/Platform:$Platform"
        )

        if (-not [string]::IsNullOrWhiteSpace($TestCaseFilter)) {
            $vstestArguments += "/TestCaseFilter:$TestCaseFilter"
        }

        & $vstest @vstestArguments
        if ($LASTEXITCODE -ne 0) {
            throw "Packaged UI automation tests failed."
        }
        $summary.Add("Packaged UI automation tests passed.")
    }

    if (-not $SkipDependencyAudit) {
        if (-not $SkipRegister) {
            Invoke-Step -Title "Ensure packaged app is not already running before dependency audit" -Action {
                Stop-AppProcessFamily `
                    -ExecutableName $appMetadata.ExecutableName `
                    -ExpectedInstallLocation $releaseInstallLocation `
                    -Reason "dependency audit"
            }

            Invoke-Step -Title "Register packaged app for dependency audit" -Action {
                $script:releaseRegistrationOwned = Register-RepoLooseFilePackage `
                    -ManifestPath $releaseManifestPath `
                    -Summary $summary `
                    -SuccessSummary "Packaged app registration for dependency audit passed." `
                    -RefreshSummary "Packaged app registration for dependency audit refreshed the existing loose-file package registration."
            }
        }

        Invoke-Step -Title "Audit packaged dependencies" -Action {
            $auditArguments = @(
                "-ExecutionPolicy", "Bypass",
                "-File", $dependencyAuditPath,
                "-PackageName", $appMetadata.IdentityName,
                "-ExecutableName", $appMetadata.ExecutableName
            )

            if (-not [string]::IsNullOrWhiteSpace($DumpbinPath)) {
                $auditArguments += @("-DumpbinPath", $DumpbinPath)
            }

            & powershell @auditArguments
            if ($LASTEXITCODE -ne 0) {
                throw "Dependency audit failed."
            }
            $summary.Add("Packaged dependency audit passed.")
        }
    }
}
finally {
    if (-not $SkipRegister) {
        if ($script:releaseRegistrationOwned) {
            Invoke-Step -Title "Cleanup CI package registration" -Action {
                Cleanup-RepoLooseFilePackage `
                    -ExpectedInstallLocation (Split-Path -Path $releaseManifestPath -Parent) `
                    -Summary $summary `
                    -SuccessSummary "Packaged app cleanup removed the CI package registration." `
                    -SkipSummary "Packaged app cleanup skipped (CI package registration not active)."
            }
        }

        if ($script:automationRegistrationOwned) {
            Invoke-Step -Title "Cleanup automation package registration" -Action {
                Cleanup-RepoLooseFilePackage `
                    -ExpectedInstallLocation (Split-Path -Path $uiAutomationManifestPath -Parent) `
                    -Summary $summary `
                    -SuccessSummary "Packaged app cleanup removed the automation registration." `
                    -SkipSummary "Packaged app cleanup skipped (automation registration not active)."
            }
        }
    }
}

$finishedAt = Get-Date
$elapsed = $finishedAt - $startedAt

Write-Host ""
Write-Host "Release gate complete in $($elapsed.ToString())."
Write-Host "Summary:"
$summary | ForEach-Object { Write-Host " - $_" }
