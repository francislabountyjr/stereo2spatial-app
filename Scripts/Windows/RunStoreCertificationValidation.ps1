param(
    [string]$PackagePath = "",
    [string]$EvidencePath = "",
    [string]$Version = "",
    [string]$AppCertPath = "",
    [string]$ReportOutputPath = "",
    [string]$MsBuildPath = "",
    [switch]$BuildStorePackage,
    [switch]$SkipStorePackageBuild,
    [switch]$SkipReleaseGate
)

$ErrorActionPreference = "Stop"

. (Join-Path $PSScriptRoot "StoreSubmissionArtifacts.ps1")

function Resolve-RepoRoot {
    if (-not $PSScriptRoot) {
        throw "PSScriptRoot is not available."
    }

    return (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
}

function Resolve-AppCertPath {
    param([string]$PreferredPath)

    if ($PreferredPath -and (Test-Path -LiteralPath $PreferredPath)) {
        return (Resolve-Path -LiteralPath $PreferredPath).Path
    }

    $command = Get-Command appcert.exe -ErrorAction SilentlyContinue
    if ($command) {
        return $command.Source
    }

    $candidatePaths = @(
        "C:\Program Files (x86)\Windows Kits\10\App Certification Kit\appcert.exe",
        "C:\Program Files\Windows Kits\10\App Certification Kit\appcert.exe"
    )

    foreach ($candidatePath in $candidatePaths) {
        if (Test-Path -LiteralPath $candidatePath) {
            return $candidatePath
        }
    }

    throw "appcert.exe not found. Install the Windows App Certification Kit or pass -AppCertPath explicitly."
}

function Test-IsAdministrator {
    $identity = [Security.Principal.WindowsIdentity]::GetCurrent()
    $principal = [Security.Principal.WindowsPrincipal]::new($identity)
    return $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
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

$repoRoot = Resolve-RepoRoot
$appCert = Resolve-AppCertPath -PreferredPath $AppCertPath
$buildStoreSubmissionPath = Join-Path $repoRoot "Scripts\Windows\BuildStoreSubmission.ps1"
$storePolicy = Get-StoreSubmissionPolicy
$summary = [System.Collections.Generic.List[string]]::new()

if (-not (Test-IsAdministrator)) {
    throw @"
Windows App Certification Kit validation must be run from an elevated PowerShell session.
Reopen PowerShell as Administrator, then rerun this script.
"@
}

if ($BuildStorePackage -and $SkipStorePackageBuild) {
    throw "Do not combine -BuildStorePackage and -SkipStorePackageBuild."
}
if ($SkipReleaseGate -and -not $BuildStorePackage) {
    throw "-SkipReleaseGate applies only when -BuildStorePackage is specified."
}

$resolvedPackagePath = ""
$resolvedEvidencePath = $EvidencePath
$expectedPackageHash = ""
if ([string]::IsNullOrWhiteSpace($PackagePath)) {
    if ([string]::IsNullOrWhiteSpace($Version)) {
        throw "Specify -PackagePath, or specify -Version so the validated release evidence can be used."
    }

    if ($BuildStorePackage) {
        if (-not [string]::IsNullOrWhiteSpace($resolvedEvidencePath)) {
            throw "Do not pass -EvidencePath when building. The newly built version's canonical release evidence is used automatically."
        }

        $buildArguments = @(
            "-ExecutionPolicy", "Bypass",
            "-File", $buildStoreSubmissionPath,
            "-Version", $Version
        )

        if (-not [string]::IsNullOrWhiteSpace($MsBuildPath)) {
            $buildArguments += @("-MsBuildPath", $MsBuildPath)
        }

        if ($SkipReleaseGate) {
            $buildArguments += "-SkipReleaseGate"
        }

        Invoke-Step -Title "Build Store submission package" -Action {
            & powershell @buildArguments
            if ($LASTEXITCODE -ne 0) {
                throw "Store submission build failed."
            }

            $summary.Add("Store submission build passed.")
        }
    }

    if ([string]::IsNullOrWhiteSpace($resolvedEvidencePath)) {
        $resolvedEvidencePath = Join-Path `
            $repoRoot `
            ".artifacts\store_submission\$Version\release_evidence.json"
    }

    $evidence = Confirm-StoreSubmissionEvidence `
        -EvidencePath $resolvedEvidencePath `
        -Policy $storePolicy
    if ([string]$evidence.version -cne $Version) {
        throw "Release evidence version '$($evidence.version)' does not match requested version '$Version'."
    }

    $resolvedPackagePath = [string]$evidence.validated_msix_path
    $expectedPackageHash = [string]$evidence.validated_msix_sha256
    $summary.Add("Validated the Store upload and its release evidence before WACK.")
}
else {
    if ([string]::IsNullOrWhiteSpace($resolvedEvidencePath)) {
        throw "Explicit -PackagePath requires -EvidencePath so WACK cannot validate bytes from a different Store upload."
    }

    $resolvedPackagePath = (Resolve-Path -LiteralPath $PackagePath).Path
    $evidence = Confirm-StoreSubmissionEvidence `
        -EvidencePath $resolvedEvidencePath `
        -Policy $storePolicy
    if (-not [string]::IsNullOrWhiteSpace($Version) -and
        [string]$evidence.version -cne $Version) {
        throw "Release evidence version '$($evidence.version)' does not match requested version '$Version'."
    }

    $identity = Get-StorePackageIdentity -PackagePath $resolvedPackagePath
    $expectedVersion = [string]$evidence.version
    Confirm-StorePackageIdentity `
        -Identity $identity `
        -Policy $storePolicy `
        -ExpectedVersion $expectedVersion `
        -ArtifactLabel "WACK package"

    $packageHash = Get-StoreArtifactSha256 -Path $resolvedPackagePath
    $expectedPackageHash = [string]$evidence.validated_msix_sha256
    if ($packageHash -cne $expectedPackageHash) {
        throw "Explicit WACK package SHA-256 '$packageHash' does not match the package extracted from the Store upload '$expectedPackageHash'."
    }
    $summary.Add("Validated the explicit WACK package against Store upload release evidence.")
}

if ([System.IO.Path]::GetExtension($resolvedPackagePath) -ne ".msix") {
    throw "WACK validation requires a .msix package path. Received '$resolvedPackagePath'."
}

$certificationPackageSourcePath = $resolvedPackagePath
$resolvedReportOutputPath = if ($ReportOutputPath) {
    if ([System.IO.Path]::IsPathRooted($ReportOutputPath)) {
        $ReportOutputPath
    }
    else {
        Join-Path $repoRoot $ReportOutputPath
    }
}
else {
    Join-Path (Split-Path -Path $certificationPackageSourcePath -Parent) "wack-report.xml"
}

$resolvedReportOutputPath = [System.IO.Path]::GetFullPath($resolvedReportOutputPath)
if ([System.IO.Path]::GetExtension($resolvedReportOutputPath) -ne ".xml") {
    throw "WACK report output must use the .xml extension. Received '$resolvedReportOutputPath'."
}

$protectedArtifactPaths = @(
    $certificationPackageSourcePath,
    [string]$resolvedEvidencePath,
    [string]$evidence.msixupload_path,
    [string]$evidence.validated_msix_path,
    [string]$evidence.msix_path,
    [string]$evidence.symbol_package_path
) | Where-Object { -not [string]::IsNullOrWhiteSpace($_) }
foreach ($protectedArtifactPath in $protectedArtifactPaths) {
    $resolvedProtectedPath = [System.IO.Path]::GetFullPath($protectedArtifactPath)
    if ($resolvedReportOutputPath.Equals(
            $resolvedProtectedPath,
            [StringComparison]::OrdinalIgnoreCase)) {
        throw "WACK report output '$resolvedReportOutputPath' must not overwrite a validated Store artifact or its release evidence."
    }
}

$reportDirectory = Split-Path -Path $resolvedReportOutputPath -Parent
if (-not (Test-Path -LiteralPath $reportDirectory)) {
    New-Item -ItemType Directory -Path $reportDirectory -Force | Out-Null
}

$wackWorkPackagePath = Join-Path `
(Split-Path -Path $certificationPackageSourcePath -Parent) `
(".wack-input-{0}.msix" -f [Guid]::NewGuid().ToString("N"))
try {
    Copy-Item `
        -LiteralPath $certificationPackageSourcePath `
        -Destination $wackWorkPackagePath
    $wackWorkPackageHash = Get-StoreArtifactSha256 -Path $wackWorkPackagePath
    if ($wackWorkPackageHash -cne $expectedPackageHash) {
        throw "WACK work package SHA-256 '$wackWorkPackageHash' does not match validated Store upload package '$expectedPackageHash'."
    }

    Invoke-Step -Title "Reset WACK session" -Action {
        & $appCert reset
        if ($LASTEXITCODE -ne 0) {
            throw "WACK reset failed."
        }

        $summary.Add("WACK session reset passed.")
    }

    Invoke-Step -Title "Run Windows App Certification Kit" -Action {
        & $appCert test -appxpackagepath $wackWorkPackagePath -reportoutputpath $resolvedReportOutputPath
        if ($LASTEXITCODE -ne 0) {
            throw "Windows App Certification Kit validation failed."
        }

        $summary.Add("Windows App Certification Kit validation passed.")
    }
}
finally {
    if (Test-Path -LiteralPath $wackWorkPackagePath) {
        Remove-Item -LiteralPath $wackWorkPackagePath -Force
    }
}

$summary.Add("Validated package from Store upload: $certificationPackageSourcePath")
$summary.Add("Certification report: $resolvedReportOutputPath")

Write-Host ""
Write-Host "Store certification validation complete."
Write-Host "Summary:"
$summary | ForEach-Object { Write-Host " - $_" }
