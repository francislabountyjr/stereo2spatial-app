[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string]$ManifestPath,

    [switch]$Launch
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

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

function Test-PathIsEncrypted {
    param(
        [Parameter(Mandatory = $true)]
        [string]$Path
    )

    if (-not (Test-Path -LiteralPath $Path)) {
        return $false
    }

    $item = Get-Item -LiteralPath $Path -Force
    return (($item.Attributes -band [System.IO.FileAttributes]::Encrypted) -ne 0)
}

function Test-PathWithinRoot {
    param(
        [Parameter(Mandatory = $true)]
        [string]$CandidatePath,
        [Parameter(Mandatory = $true)]
        [string]$RootPath
    )

    $candidate = Normalize-PathString $CandidatePath
    $root = Normalize-PathString $RootPath
    if ([string]::IsNullOrWhiteSpace($candidate) -or [string]::IsNullOrWhiteSpace($root)) {
        return $false
    }

    if ($candidate.Length -lt $root.Length) {
        return $false
    }

    if (-not $candidate.StartsWith($root, [System.StringComparison]::OrdinalIgnoreCase)) {
        return $false
    }

    return $candidate.Length -eq $root.Length -or $candidate[$root.Length] -eq '\'
}

function Test-RelativePathExcluded {
    param(
        [Parameter(Mandatory = $true)]
        [string]$RelativePath,
        [string[]]$ExcludedRelativePaths
    )

    foreach ($excludedRelativePath in $ExcludedRelativePaths) {
        if ([string]::IsNullOrWhiteSpace($excludedRelativePath)) {
            continue
        }

        if ($RelativePath.Equals($excludedRelativePath, [System.StringComparison]::OrdinalIgnoreCase) -or
            $RelativePath.StartsWith($excludedRelativePath + "\", [System.StringComparison]::OrdinalIgnoreCase)) {
            return $true
        }
    }

    return $false
}

function Copy-StateTreeByStream {
    param(
        [Parameter(Mandatory = $true)]
        [string]$SourcePath,
        [Parameter(Mandatory = $true)]
        [string]$DestinationPath
    )

    if (-not (Test-Path -LiteralPath $SourcePath)) {
        return
    }

    New-Item -ItemType Directory -Path $DestinationPath -Force | Out-Null

    $sourceRoot = (Resolve-Path -LiteralPath $SourcePath).Path.TrimEnd('\')
    $excludedRelativePaths = @()
    if ([System.StringComparer]::OrdinalIgnoreCase.Equals([System.IO.Path]::GetFileName($SourcePath), "LocalState")) {
        $excludedRelativePaths += "automation"
    }

    $entries = @(Get-ChildItem -LiteralPath $SourcePath -Recurse -Force -ErrorAction SilentlyContinue)
    foreach ($entry in $entries | Sort-Object @{ Expression = { if ($_.PSIsContainer) { 0 } else { 1 } } }, FullName) {
        $relativePath = $entry.FullName.Substring($sourceRoot.Length).TrimStart('\')
        if ([string]::IsNullOrWhiteSpace($relativePath) -or
            (Test-RelativePathExcluded -RelativePath $relativePath -ExcludedRelativePaths $excludedRelativePaths)) {
            continue
        }

        $destinationEntryPath = Join-Path $DestinationPath $relativePath
        if ($entry.PSIsContainer) {
            New-Item -ItemType Directory -Path $destinationEntryPath -Force | Out-Null
            continue
        }

        $destinationParentPath = Split-Path -Path $destinationEntryPath -Parent
        if (-not [string]::IsNullOrWhiteSpace($destinationParentPath)) {
            New-Item -ItemType Directory -Path $destinationParentPath -Force | Out-Null
        }

        $sourceStream = [System.IO.File]::Open(
            $entry.FullName,
            [System.IO.FileMode]::Open,
            [System.IO.FileAccess]::Read,
            [System.IO.FileShare]::Read)
        try {
            $destinationStream = [System.IO.File]::Open(
                $destinationEntryPath,
                [System.IO.FileMode]::Create,
                [System.IO.FileAccess]::Write,
                [System.IO.FileShare]::None)
            try {
                $sourceStream.CopyTo($destinationStream)
            }
            finally {
                $destinationStream.Dispose()
            }
        }
        finally {
            $sourceStream.Dispose()
        }

        [System.IO.File]::SetCreationTimeUtc($destinationEntryPath, $entry.CreationTimeUtc)
        [System.IO.File]::SetLastWriteTimeUtc($destinationEntryPath, $entry.LastWriteTimeUtc)
    }
}

function Copy-StateTree {
    param(
        [Parameter(Mandatory = $true)]
        [string]$SourcePath,
        [Parameter(Mandatory = $true)]
        [string]$DestinationPath
    )

    if (-not (Test-Path -LiteralPath $SourcePath)) {
        return
    }

    if (Test-PathIsEncrypted -Path $SourcePath) {
        Copy-StateTreeByStream -SourcePath $SourcePath -DestinationPath $DestinationPath
        return
    }

    New-Item -ItemType Directory -Path $DestinationPath -Force | Out-Null

    $robocopyArguments = @(
        $SourcePath
        $DestinationPath
        "/E"
        "/COPY:DAT"
        "/DCOPY:DAT"
        "/R:1"
        "/W:1"
        "/NFL"
        "/NDL"
        "/NJH"
        "/NJS"
        "/NP"
    )

    if ([System.StringComparer]::OrdinalIgnoreCase.Equals([System.IO.Path]::GetFileName($SourcePath), "LocalState")) {
        $robocopyArguments += @("/XD", (Join-Path $SourcePath "automation"))
    }

    & robocopy @robocopyArguments | Out-Null
    $robocopyExitCode = $LASTEXITCODE
    if ($robocopyExitCode -ge 8) {
        throw "robocopy failed copying '$SourcePath' to '$DestinationPath' with exit code $robocopyExitCode."
    }
}

function Get-RepoPackages {
    param(
        [Parameter(Mandatory = $true)]
        [string]$RepoRoot
    )

    $normalizedRepoRoot = Normalize-PathString $RepoRoot
    return @(
        Get-AppxPackage -ErrorAction SilentlyContinue | Where-Object {
            -not [string]::IsNullOrWhiteSpace($_.InstallLocation) -and
            (Test-PathWithinRoot -CandidatePath $_.InstallLocation -RootPath $normalizedRepoRoot)
        }
    )
}

function Get-PackageDataRoot {
    param(
        [Parameter(Mandatory = $true)]
        [string]$PackageFamilyName
    )

    return Join-Path $env:LOCALAPPDATA ("Packages\" + $PackageFamilyName)
}

function Get-PackageLocalStatePath {
    param(
        [Parameter(Mandatory = $true)]
        [string]$PackageFamilyName
    )

    return Join-Path (Get-PackageDataRoot -PackageFamilyName $PackageFamilyName) "LocalState"
}

function Get-PackageSettingsPath {
    param(
        [Parameter(Mandatory = $true)]
        [string]$PackageFamilyName
    )

    return Join-Path (Get-PackageDataRoot -PackageFamilyName $PackageFamilyName) "Settings"
}

function Get-PackageModelsPath {
    param(
        [Parameter(Mandatory = $true)]
        [string]$PackageFamilyName
    )

    return Join-Path (Get-PackageLocalStatePath -PackageFamilyName $PackageFamilyName) "models"
}

function Get-PathTreeSummary {
    param(
        [Parameter(Mandatory = $true)]
        [string]$Path
    )

    $summary = [ordered]@{
        Exists = $false
        FileCount = 0
        DirectoryCount = 0
        TotalBytes = [int64]0
    }

    if (-not (Test-Path -LiteralPath $Path)) {
        return [pscustomobject]$summary
    }

    $summary.Exists = $true
    $entries = @(Get-ChildItem -LiteralPath $Path -Recurse -Force -ErrorAction SilentlyContinue)
    foreach ($entry in $entries) {
        if ($entry.PSIsContainer) {
            $summary.DirectoryCount++
            continue
        }

        $summary.FileCount++
        if ($null -ne $entry.Length) {
            $summary.TotalBytes += [int64]$entry.Length
        }
    }

    return [pscustomobject]$summary
}

function Assert-TreeSummaryPreserved {
    param(
        [Parameter(Mandatory = $true)]
        [object]$Expected,
        [Parameter(Mandatory = $true)]
        [object]$Actual,
        [Parameter(Mandatory = $true)]
        [string]$Label
    )

    if ($Expected.FileCount -eq 0 -and $Expected.DirectoryCount -eq 0) {
        return
    }

    if (-not $Actual.Exists -or
        $Actual.FileCount -lt $Expected.FileCount -or
        $Actual.DirectoryCount -lt $Expected.DirectoryCount -or
        $Actual.TotalBytes -lt $Expected.TotalBytes) {
        throw "$Label did not preserve the managed model files. Expected files=$($Expected.FileCount), directories=$($Expected.DirectoryCount), bytes=$($Expected.TotalBytes). Actual files=$($Actual.FileCount), directories=$($Actual.DirectoryCount), bytes=$($Actual.TotalBytes)."
    }
}

function Get-PathStateTimestamp {
    param(
        [Parameter(Mandatory = $true)]
        [string]$Path
    )

    if (-not (Test-Path -LiteralPath $Path)) {
        return [datetime]::MinValue
    }

    $entries = @(Get-ChildItem -LiteralPath $Path -Recurse -Force -ErrorAction SilentlyContinue)
    if ($entries.Count -eq 0) {
        return (Get-Item -LiteralPath $Path).LastWriteTimeUtc
    }

    return ($entries | Sort-Object LastWriteTimeUtc -Descending | Select-Object -First 1).LastWriteTimeUtc
}

function Get-PackageStateTimestamp {
    param(
        [Parameter(Mandatory = $true)]
        [string]$PackageFamilyName
    )

    $localStateTimestamp = Get-PathStateTimestamp -Path (Get-PackageLocalStatePath -PackageFamilyName $PackageFamilyName)
    $settingsTimestamp = Get-PathStateTimestamp -Path (Get-PackageSettingsPath -PackageFamilyName $PackageFamilyName)
    return ($localStateTimestamp, $settingsTimestamp | Sort-Object -Descending | Select-Object -First 1)
}

function Resolve-StateSourcePackage {
    param(
        [Parameter(Mandatory = $true)]
        [object[]]$Packages,
        [Parameter(Mandatory = $true)]
        [string]$PreferredInstallLocation
    )

    $normalizedPreferredInstallLocation = Normalize-PathString $PreferredInstallLocation
    $exactMatch = $Packages |
        Where-Object { (Normalize-PathString $_.InstallLocation) -eq $normalizedPreferredInstallLocation } |
        Select-Object -First 1
    if ($exactMatch) {
        return $exactMatch
    }

    return $Packages |
        Sort-Object @{ Expression = { Get-PackageStateTimestamp -PackageFamilyName $_.PackageFamilyName } } -Descending |
        Select-Object -First 1
}

function Remove-StaleAutomationOverrideFile {
    param(
        [Parameter(Mandatory = $true)]
        [string]$Path
    )

    if (-not (Test-Path -LiteralPath $Path)) {
        return
    }

    Remove-Item -LiteralPath $Path -Force -ErrorAction SilentlyContinue
}

$resolvedManifestPath = (Resolve-Path -LiteralPath $ManifestPath).Path
$installRoot = Split-Path -Path $resolvedManifestPath -Parent
$repoRoot = Normalize-PathString (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$backupRoot = Join-Path $repoRoot (".app_state\package_state_backups\Stereo2Spatial\" + (Get-Date -Format "yyyyMMdd-HHmmss"))
$registrationSucceeded = $false
$shouldRestoreLocalState = $false
$shouldRestoreSettings = $false
$shouldRestoreModels = $false
$backupLocalStatePath = Join-Path $backupRoot "LocalState"
$backupSettingsPath = Join-Path $backupRoot "Settings"
$backupModelsPath = Join-Path $backupRoot "Models"
$sourceModelsSummary = $null

try {
    Get-Process -Name "Stereo2Spatial" -ErrorAction SilentlyContinue | Stop-Process -Force

    $repoPackages = @(Get-RepoPackages -RepoRoot $repoRoot)
    $sourcePackage = Resolve-StateSourcePackage -Packages $repoPackages -PreferredInstallLocation $installRoot
    if ($sourcePackage) {
        $sourceLocalStatePath = Get-PackageLocalStatePath -PackageFamilyName $sourcePackage.PackageFamilyName
        if (Test-Path -LiteralPath $sourceLocalStatePath) {
            Copy-StateTree -SourcePath $sourceLocalStatePath -DestinationPath $backupLocalStatePath
            $shouldRestoreLocalState = $true
        }

        $sourceModelsPath = Get-PackageModelsPath -PackageFamilyName $sourcePackage.PackageFamilyName
        $sourceModelsSummary = Get-PathTreeSummary -Path $sourceModelsPath
        if ($sourceModelsSummary.Exists -and
            ($sourceModelsSummary.FileCount -gt 0 -or $sourceModelsSummary.DirectoryCount -gt 0)) {
            Copy-StateTree -SourcePath $sourceModelsPath -DestinationPath $backupModelsPath
            $backupModelsSummary = Get-PathTreeSummary -Path $backupModelsPath
            Assert-TreeSummaryPreserved `
                -Expected $sourceModelsSummary `
                -Actual $backupModelsSummary `
                -Label "Managed model backup"
            $shouldRestoreModels = $true
        }

        $sourceSettingsPath = Get-PackageSettingsPath -PackageFamilyName $sourcePackage.PackageFamilyName
        if (Test-Path -LiteralPath $sourceSettingsPath) {
            Copy-StateTree -SourcePath $sourceSettingsPath -DestinationPath $backupSettingsPath
            $shouldRestoreSettings = $true
        }
    }

    foreach ($package in $repoPackages) {
        $overridePath = Join-Path (Get-PackageLocalStatePath -PackageFamilyName $package.PackageFamilyName) "automation\pending_launch_overrides.txt"
        Remove-StaleAutomationOverrideFile -Path $overridePath
        Remove-AppxPackage -Package $package.PackageFullName
    }

    Add-AppxPackage -Register $resolvedManifestPath -ForceApplicationShutdown
    Start-Sleep -Seconds 1

    $registeredPackage = Get-AppxPackage -ErrorAction SilentlyContinue |
        Where-Object { (Normalize-PathString $_.InstallLocation) -eq (Normalize-PathString $installRoot) } |
        Select-Object -First 1
    if (-not $registeredPackage) {
        throw "Could not resolve the newly registered package at '$installRoot'."
    }

    if ($shouldRestoreLocalState) {
        $destinationLocalStatePath = Get-PackageLocalStatePath -PackageFamilyName $registeredPackage.PackageFamilyName
        Copy-StateTree -SourcePath $backupLocalStatePath -DestinationPath $destinationLocalStatePath
        Remove-StaleAutomationOverrideFile -Path (Join-Path $destinationLocalStatePath "automation\pending_launch_overrides.txt")
    }

    if ($shouldRestoreModels) {
        $destinationModelsPath = Get-PackageModelsPath -PackageFamilyName $registeredPackage.PackageFamilyName
        Copy-StateTree -SourcePath $backupModelsPath -DestinationPath $destinationModelsPath
        $restoredModelsSummary = Get-PathTreeSummary -Path $destinationModelsPath
        Assert-TreeSummaryPreserved `
            -Expected $sourceModelsSummary `
            -Actual $restoredModelsSummary `
            -Label "Managed model restore"
    }

    if ($shouldRestoreSettings) {
        $destinationSettingsPath = Get-PackageSettingsPath -PackageFamilyName $registeredPackage.PackageFamilyName
        Copy-StateTree -SourcePath $backupSettingsPath -DestinationPath $destinationSettingsPath
    }

    if ($Launch) {
        $appUserModelId = $registeredPackage.PackageFamilyName + "!App"
        Start-Process explorer.exe -ArgumentList ("shell:AppsFolder\" + $appUserModelId) | Out-Null
    }

    $registrationSucceeded = $true
}
finally {
    if (-not $registrationSucceeded) {
        Write-Warning "Package registration did not complete cleanly. Preserved backup state at '$backupRoot'."
    }
}
