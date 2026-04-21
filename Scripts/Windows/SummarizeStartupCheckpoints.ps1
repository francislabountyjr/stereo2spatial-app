[CmdletBinding()]
param(
    [ValidateSet("Dev", "Automation")]
    [string]$Channel = "Dev",
    [string]$PackageName = "",
    [string]$LogsPath = "",
    [switch]$Launch,
    [int]$TimeoutSeconds = 45,
    [string]$OutputJsonPath = "",
    [int]$WarnIfFinalElapsedMsExceeds = 0,
    [int]$FailIfFinalElapsedMsExceeds = 0
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

function Resolve-DefaultPackageName {
    param([string]$ResolvedChannel)

    $manifestRelativePath = switch ($ResolvedChannel) {
        "Automation" { "Stereo2Spatial\Stereo2Spatial\Package.Automation.appxmanifest" }
        default { "Stereo2Spatial\Stereo2Spatial\Package.appxmanifest" }
    }

    $manifestPath = Join-Path (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path $manifestRelativePath
    if (-not (Test-Path -LiteralPath $manifestPath)) {
        throw "Package manifest '$manifestPath' was not found."
    }

    [xml]$manifest = Get-Content -LiteralPath $manifestPath
    $namespaceManager = New-Object System.Xml.XmlNamespaceManager($manifest.NameTable)
    $namespaceManager.AddNamespace("appx", "http://schemas.microsoft.com/appx/manifest/foundation/windows10")
    $identity = $manifest.SelectSingleNode("/appx:Package/appx:Identity", $namespaceManager)
    if ($null -eq $identity -or [string]::IsNullOrWhiteSpace([string]$identity.Name)) {
        throw "Package manifest '$manifestPath' did not define a valid Identity Name."
    }

    return [string]$identity.Name
}

function Resolve-LogsRoot {
    param(
        [string]$ResolvedLogsPath,
        [string]$ResolvedPackageName,
        [switch]$AllowMissing
    )

    if (-not [string]::IsNullOrWhiteSpace($ResolvedLogsPath)) {
        if (-not (Test-Path -LiteralPath $ResolvedLogsPath -PathType Container)) {
            throw "Logs path '$ResolvedLogsPath' does not exist or is not a directory."
        }

        return (Resolve-Path -LiteralPath $ResolvedLogsPath).Path
    }

    $package = Get-AppxPackage -Name $ResolvedPackageName -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($null -eq $package) {
        throw "Installed package '$ResolvedPackageName' was not found. Register the package first or pass -LogsPath explicitly."
    }

    $candidate = Join-Path $env:LOCALAPPDATA ("Packages\" + $package.PackageFamilyName + "\LocalState\logs")
    if (-not $AllowMissing -and -not (Test-Path -LiteralPath $candidate -PathType Container)) {
        throw "Resolved logs root '$candidate' does not exist yet."
    }

    if (Test-Path -LiteralPath $candidate -PathType Container) {
        return (Resolve-Path -LiteralPath $candidate).Path
    }

    return $candidate
}

function Get-LatestSessionLog {
    param([string]$ResolvedLogsRoot)

    if (-not (Test-Path -LiteralPath $ResolvedLogsRoot -PathType Container)) {
        return $null
    }

    return Get-ChildItem -LiteralPath $ResolvedLogsRoot -Filter "*.jsonl" -File -ErrorAction SilentlyContinue |
        Sort-Object LastWriteTimeUtc -Descending |
        Select-Object -First 1
}

function Get-RecentSessionLogs {
    param([string]$ResolvedLogsRoot)

    if (-not (Test-Path -LiteralPath $ResolvedLogsRoot -PathType Container)) {
        return @()
    }

    return @(
        Get-ChildItem -LiteralPath $ResolvedLogsRoot -Filter "*.jsonl" -File -ErrorAction SilentlyContinue |
            Sort-Object LastWriteTimeUtc -Descending
    )
}

function Parse-CheckpointDetails {
    param([string]$Details)

    $result = @{}
    if ([string]::IsNullOrWhiteSpace($Details)) {
        return $result
    }

    foreach ($part in ($Details -split ";")) {
        $trimmed = $part.Trim()
        if ([string]::IsNullOrWhiteSpace($trimmed)) {
            continue
        }

        $separatorIndex = $trimmed.IndexOf("=")
        if ($separatorIndex -lt 0) {
            continue
        }

        $key = $trimmed.Substring(0, $separatorIndex).Trim()
        $value = $trimmed.Substring($separatorIndex + 1).Trim()
        if (-not [string]::IsNullOrWhiteSpace($key)) {
            $result[$key] = $value
        }
    }

    return $result
}

function Get-StartupCheckpointSummary {
    param([string]$SessionLogPath)

    $records = [System.Collections.Generic.List[object]]::new()
    foreach ($line in Get-Content -LiteralPath $SessionLogPath -ErrorAction Stop) {
        if ([string]::IsNullOrWhiteSpace($line)) {
            continue
        }

        try {
            $entry = $line | ConvertFrom-Json -ErrorAction Stop
        }
        catch {
            continue
        }

        if ($entry.event -ne "shell.startup_checkpoint") {
            continue
        }

        $detailMap = Parse-CheckpointDetails -Details ([string]$entry.details)
        $elapsedMs = $null
        if ($detailMap.ContainsKey("elapsed_ms")) {
            [void][int]::TryParse([string]$detailMap["elapsed_ms"], [ref]$elapsedMs)
        }

        $record = [pscustomobject]@{
            TimestampUtc = [string]$entry.ts_utc
            SessionId = [string]$entry.session_id
            Checkpoint = if ($detailMap.ContainsKey("checkpoint")) { [string]$detailMap["checkpoint"] } else { "" }
            ElapsedMs = $elapsedMs
            Details = [string]$entry.details
        }
        $records.Add($record)
    }

    if ($records.Count -eq 0) {
        return $null
    }

    $finalRecord = $records[$records.Count - 1]
    return [pscustomobject]@{
        SessionLogPath = $SessionLogPath
        SessionId = $finalRecord.SessionId
        FinalCheckpoint = $finalRecord.Checkpoint
        FinalElapsedMs = $finalRecord.ElapsedMs
        Records = @($records)
    }
}

function Wait-ForCheckpointSummary {
    param(
        [string]$ResolvedLogsRoot,
        [string]$PreviousLogPath,
        [int]$ResolvedTimeoutSeconds
    )

    $deadline = [DateTime]::UtcNow.AddSeconds($ResolvedTimeoutSeconds)
    while ([DateTime]::UtcNow -lt $deadline) {
        $latestLog = Get-LatestSessionLog -ResolvedLogsRoot $ResolvedLogsRoot
        if ($null -ne $latestLog -and $latestLog.FullName -ne $PreviousLogPath) {
            $summary = Get-StartupCheckpointSummary -SessionLogPath $latestLog.FullName
            if ($null -ne $summary -and $summary.FinalCheckpoint -eq "initial_snapshot_published") {
                return $summary
            }
        }

        Start-Sleep -Milliseconds 250
    }

    return $null
}

function Get-LatestCheckpointSummary {
    param([string]$ResolvedLogsRoot)

    foreach ($logFile in Get-RecentSessionLogs -ResolvedLogsRoot $ResolvedLogsRoot) {
        $summary = Get-StartupCheckpointSummary -SessionLogPath $logFile.FullName
        if ($null -ne $summary) {
            return $summary
        }
    }

    return $null
}

if ($TimeoutSeconds -le 0) {
    throw "TimeoutSeconds must be positive."
}

if ($WarnIfFinalElapsedMsExceeds -lt 0) {
    throw "WarnIfFinalElapsedMsExceeds must be zero or positive."
}

if ($FailIfFinalElapsedMsExceeds -lt 0) {
    throw "FailIfFinalElapsedMsExceeds must be zero or positive."
}

if ($WarnIfFinalElapsedMsExceeds -gt 0 -and
    $FailIfFinalElapsedMsExceeds -gt 0 -and
    $WarnIfFinalElapsedMsExceeds -gt $FailIfFinalElapsedMsExceeds) {
    throw "WarnIfFinalElapsedMsExceeds must be less than or equal to FailIfFinalElapsedMsExceeds."
}

$resolvedPackageName = if ([string]::IsNullOrWhiteSpace($PackageName)) {
    Resolve-DefaultPackageName -ResolvedChannel $Channel
}
else {
    $PackageName
}

$resolvedLogsRoot = Resolve-LogsRoot `
    -ResolvedLogsPath $LogsPath `
    -ResolvedPackageName $resolvedPackageName `
    -AllowMissing:$Launch
$previousLog = Get-LatestSessionLog -ResolvedLogsRoot $resolvedLogsRoot
$summary = $null

if ($Launch) {
    $package = Get-AppxPackage -Name $resolvedPackageName -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($null -eq $package) {
        throw "Installed package '$resolvedPackageName' was not found. Register the package first or omit -Launch."
    }

    $appUserModelId = $package.PackageFamilyName + "!App"
    Start-Process explorer.exe -ArgumentList ("shell:AppsFolder\" + $appUserModelId) | Out-Null
    $summary = Wait-ForCheckpointSummary `
        -ResolvedLogsRoot $resolvedLogsRoot `
        -PreviousLogPath $(if ($null -ne $previousLog) { $previousLog.FullName } else { "" }) `
        -ResolvedTimeoutSeconds $TimeoutSeconds

    if ($null -eq $summary) {
        throw "Timed out waiting for a fresh startup checkpoint sequence in '$resolvedLogsRoot'."
    }
}
else {
    if ($null -eq (Get-LatestSessionLog -ResolvedLogsRoot $resolvedLogsRoot)) {
        throw "No session logs were found in '$resolvedLogsRoot'."
    }

    $summary = Get-LatestCheckpointSummary -ResolvedLogsRoot $resolvedLogsRoot
    if ($null -eq $summary) {
        throw "No recent session log in '$resolvedLogsRoot' contains startup checkpoint records."
    }
}

Write-Host "Package: $resolvedPackageName"
Write-Host "Logs: $resolvedLogsRoot"
Write-Host "Session log: $($summary.SessionLogPath)"
Write-Host ""
$summary.Records |
    Select-Object Checkpoint, ElapsedMs, TimestampUtc |
    Format-Table -AutoSize
Write-Host ""
Write-Host ("Final checkpoint: {0} ({1} ms)" -f $summary.FinalCheckpoint, $summary.FinalElapsedMs)

if (-not [string]::IsNullOrWhiteSpace($OutputJsonPath)) {
    $outputPayload = [pscustomobject]@{
        package = $resolvedPackageName
        logs_root = $resolvedLogsRoot
        session_log = $summary.SessionLogPath
        session_id = $summary.SessionId
        final_checkpoint = $summary.FinalCheckpoint
        final_elapsed_ms = $summary.FinalElapsedMs
        records = $summary.Records
    }

    $outputDirectory = Split-Path -Path $OutputJsonPath -Parent
    if (-not [string]::IsNullOrWhiteSpace($outputDirectory)) {
        New-Item -ItemType Directory -Path $outputDirectory -Force | Out-Null
    }

    $outputPayload | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath $OutputJsonPath -Encoding UTF8
    Write-Host "Summary JSON: $OutputJsonPath"
}

if ($null -ne $summary.FinalElapsedMs -and $WarnIfFinalElapsedMsExceeds -gt 0 -and $summary.FinalElapsedMs -gt $WarnIfFinalElapsedMsExceeds) {
    Write-Warning ("Startup final checkpoint exceeded the warning budget: {0} ms > {1} ms." -f $summary.FinalElapsedMs, $WarnIfFinalElapsedMsExceeds)
}

if ($null -ne $summary.FinalElapsedMs -and $FailIfFinalElapsedMsExceeds -gt 0 -and $summary.FinalElapsedMs -gt $FailIfFinalElapsedMsExceeds) {
    throw ("Startup final checkpoint exceeded the failure budget: {0} ms > {1} ms." -f $summary.FinalElapsedMs, $FailIfFinalElapsedMsExceeds)
}
