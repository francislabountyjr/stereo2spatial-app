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

function Get-OwnedAppProcesses {
    param(
        [Parameter(Mandatory = $true)]
        [string]$ExecutableName,

        [Parameter(Mandatory = $true)]
        [string]$ExpectedInstallLocation
    )

    if ([string]::IsNullOrWhiteSpace($ExecutableName)) {
        return @()
    }

    $normalizedInstallLocation = Normalize-PathString $ExpectedInstallLocation
    if ([string]::IsNullOrWhiteSpace($normalizedInstallLocation)) {
        throw "ExpectedInstallLocation is required when resolving owned app processes."
    }

    $escapedExecutableName = $ExecutableName.Replace("'", "''")
    $candidateProcesses = @(Get-CimInstance Win32_Process -Filter "Name = '$escapedExecutableName'" -ErrorAction SilentlyContinue)
    if ($candidateProcesses.Count -eq 0) {
        return @()
    }

    $ownedProcesses = foreach ($candidateProcess in $candidateProcesses) {
        $normalizedExecutablePath = Normalize-PathString $candidateProcess.ExecutablePath
        if ([string]::IsNullOrWhiteSpace($normalizedExecutablePath)) {
            continue
        }

        $candidateInstallLocation = Normalize-PathString (Split-Path -Path $normalizedExecutablePath -Parent)
        if ($candidateInstallLocation -ne $normalizedInstallLocation) {
            continue
        }

        [pscustomobject]@{
            Id = [int]$candidateProcess.ProcessId
            Name = [string]$candidateProcess.Name
            ExecutablePath = $normalizedExecutablePath
            InstallLocation = $candidateInstallLocation
        }
    }

    return @($ownedProcesses)
}

function Stop-AppProcessFamily {
    param(
        [Parameter(Mandatory = $true)]
        [string]$ExecutableName,

        [Parameter(Mandatory = $true)]
        [string]$ExpectedInstallLocation,

        [Parameter(Mandatory = $true)]
        [string]$Reason
    )

    $normalizedInstallLocation = Normalize-PathString $ExpectedInstallLocation
    $ownedProcesses = @(Get-OwnedAppProcesses -ExecutableName $ExecutableName -ExpectedInstallLocation $normalizedInstallLocation)
    if ($ownedProcesses.Count -eq 0) {
        return
    }

    foreach ($ownedProcess in $ownedProcesses) {
        try {
            $liveProcess = Get-Process -Id $ownedProcess.Id -ErrorAction Stop
            if ($liveProcess.MainWindowHandle -ne 0) {
                $null = $liveProcess.CloseMainWindow()
            }
        }
        catch {
            Write-Verbose "Ignoring graceful-close failure for owned process $($ownedProcess.Id) before $Reason."
        }
    }

    $gracefulDeadline = (Get-Date).AddSeconds(2)
    do {
        Start-Sleep -Milliseconds 200
        $ownedProcesses = @(Get-OwnedAppProcesses -ExecutableName $ExecutableName -ExpectedInstallLocation $normalizedInstallLocation)
    } while ($ownedProcesses.Count -gt 0 -and (Get-Date) -lt $gracefulDeadline)

    foreach ($ownedProcess in $ownedProcesses) {
        try {
            Stop-Process -Id $ownedProcess.Id -Force -ErrorAction Stop
        }
        catch {
            throw "Failed to stop owned '$ExecutableName' process $($ownedProcess.Id) in '$normalizedInstallLocation' before $Reason. $($_.Exception.Message)"
        }
    }

    $deadline = (Get-Date).AddSeconds(10)
    do {
        Start-Sleep -Milliseconds 200
        $ownedProcesses = @(Get-OwnedAppProcesses -ExecutableName $ExecutableName -ExpectedInstallLocation $normalizedInstallLocation)
    } while ($ownedProcesses.Count -gt 0 -and (Get-Date) -lt $deadline)

    if ($ownedProcesses.Count -gt 0) {
        $remainingIds = ($ownedProcesses | ForEach-Object { $_.Id }) -join ", "
        throw "Owned '$ExecutableName' processes [$remainingIds] in '$normalizedInstallLocation' did not exit before $Reason."
    }
}

function Stop-AppProcessFamilies {
    param(
        [Parameter(Mandatory = $true)]
        [string]$ExecutableName,

        [Parameter(Mandatory = $true)]
        [string[]]$ExpectedInstallLocations,

        [Parameter(Mandatory = $true)]
        [string]$Reason
    )

    $normalizedInstallLocations = @(
        $ExpectedInstallLocations |
            Where-Object { -not [string]::IsNullOrWhiteSpace($_) } |
            ForEach-Object { Normalize-PathString $_ } |
            Where-Object { -not [string]::IsNullOrWhiteSpace($_) } |
            Select-Object -Unique
    )

    foreach ($expectedInstallLocation in $normalizedInstallLocations) {
        Stop-AppProcessFamily `
            -ExecutableName $ExecutableName `
            -ExpectedInstallLocation $expectedInstallLocation `
            -Reason $Reason
    }
}
