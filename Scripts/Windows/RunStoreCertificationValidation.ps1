param(
    [string]$PackagePath = "",
    [string]$Version = "",
    [string]$AppCertPath = "",
    [string]$ReportOutputPath = "",
    [string]$MsBuildPath = "",
    [switch]$SkipStorePackageBuild,
    [switch]$SkipReleaseGate
)

$ErrorActionPreference = "Stop"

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
$summary = [System.Collections.Generic.List[string]]::new()

if (-not (Test-IsAdministrator)) {
    throw @"
Windows App Certification Kit validation must be run from an elevated PowerShell session.
Reopen PowerShell as Administrator, then rerun this script.
"@
}

$resolvedPackagePath = $PackagePath
if ([string]::IsNullOrWhiteSpace($resolvedPackagePath)) {
    if ([string]::IsNullOrWhiteSpace($Version)) {
        throw "Specify -PackagePath or -Version."
    }

    if (-not $SkipStorePackageBuild) {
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

    $searchRoot = Join-Path $repoRoot ".artifacts\store_submission\$Version"
    $package = Get-ChildItem -Path $searchRoot -Filter *.msix -Recurse -ErrorAction SilentlyContinue |
        Sort-Object LastWriteTimeUtc -Descending |
        Select-Object -First 1
    if (-not $package) {
        throw "No .msix package was found under '$searchRoot'."
    }

    $resolvedPackagePath = $package.FullName
}
else {
    $resolvedPackagePath = (Resolve-Path -LiteralPath $resolvedPackagePath).Path
}

if ([System.IO.Path]::GetExtension($resolvedPackagePath) -ne ".msix") {
    throw "WACK validation requires a .msix package path. Received '$resolvedPackagePath'."
}

$resolvedReportOutputPath = if ($ReportOutputPath) {
    if ([System.IO.Path]::IsPathRooted($ReportOutputPath)) {
        $ReportOutputPath
    }
    else {
        Join-Path $repoRoot $ReportOutputPath
    }
}
else {
    Join-Path (Split-Path -Path $resolvedPackagePath -Parent) "wack-report.xml"
}

$resolvedReportOutputPath = [System.IO.Path]::GetFullPath($resolvedReportOutputPath)
$reportDirectory = Split-Path -Path $resolvedReportOutputPath -Parent
if (-not (Test-Path -LiteralPath $reportDirectory)) {
    New-Item -ItemType Directory -Path $reportDirectory -Force | Out-Null
}

Invoke-Step -Title "Reset WACK session" -Action {
    & $appCert reset
    if ($LASTEXITCODE -ne 0) {
        throw "WACK reset failed."
    }

    $summary.Add("WACK session reset passed.")
}

Invoke-Step -Title "Run Windows App Certification Kit" -Action {
    & $appCert test -appxpackagepath $resolvedPackagePath -reportoutputpath $resolvedReportOutputPath
    if ($LASTEXITCODE -ne 0) {
        throw "Windows App Certification Kit validation failed."
    }

    $summary.Add("Windows App Certification Kit validation passed.")
}

$summary.Add("Validated package: $resolvedPackagePath")
$summary.Add("Certification report: $resolvedReportOutputPath")

Write-Host ""
Write-Host "Store certification validation complete."
Write-Host "Summary:"
$summary | ForEach-Object { Write-Host " - $_" }
