param(
    [string]$PackageName = "",
    [string]$ExecutableName = "",
    [int]$LaunchSeconds = 6,
    [string]$DumpbinPath = ""
)

$ErrorActionPreference = "Stop"

. (Join-Path $PSScriptRoot "AppPackageMetadata.ps1")

function Resolve-RepoRoot {
    $scriptRoot = $PSScriptRoot
    if (-not $scriptRoot) {
        throw "PSScriptRoot is not available."
    }

    return (Resolve-Path (Join-Path $scriptRoot "..\..")).Path
}

function Resolve-DumpbinPath {
    param([string]$PreferredPath)

    if ($PreferredPath -and (Test-Path -LiteralPath $PreferredPath)) {
        return (Resolve-Path -LiteralPath $PreferredPath).Path
    }

    $command = Get-Command dumpbin.exe -ErrorAction SilentlyContinue
    if ($command) {
        return $command.Source
    }

    $candidateRoots = @(
        "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC",
        "C:\Program Files\Microsoft Visual Studio\17\Community\VC\Tools\MSVC",
        "C:\Program Files\Microsoft Visual Studio\18\Professional\VC\Tools\MSVC",
        "C:\Program Files\Microsoft Visual Studio\17\Professional\VC\Tools\MSVC"
    )

    foreach ($root in $candidateRoots) {
        if (-not (Test-Path -LiteralPath $root)) {
            continue
        }

        $dumpbin = Get-ChildItem -LiteralPath $root -Recurse -Filter dumpbin.exe -ErrorAction SilentlyContinue |
            Sort-Object FullName -Descending |
            Select-Object -First 1
        if ($dumpbin) {
            return $dumpbin.FullName
        }
    }

    throw "dumpbin.exe not found. Pass -DumpbinPath explicitly."
}

function Get-StaticDependencies {
    param(
        [string]$Dumpbin,
        [string]$BinaryPath
    )

    $lines = & $Dumpbin /dependents $BinaryPath 2>$null
    if ($LASTEXITCODE -ne 0) {
        return @()
    }

    $dependencies = New-Object System.Collections.Generic.List[string]
    $capture = $false
    foreach ($line in $lines) {
        if ($line -match "Image has the following dependencies:") {
            $capture = $true
            continue
        }

        if (-not $capture) {
            continue
        }

        if ($line -match "^\s*$") {
            if ($dependencies.Count -gt 0) {
                break
            }
            continue
        }

        if ($line -match "^\s+([^\s].+)$") {
            $dependencies.Add($Matches[1].Trim())
        }
    }

    return $dependencies
}

function Get-InterestingModuleKind {
    param([string]$ModuleName)

    $name = $ModuleName.ToLowerInvariant()
    if ($name -match "^(torch|c10|caffe2|shm|uv)\.dll$") { return "torch" }
    if ($name -match "^(torch_|c10_).+\.dll$") { return "torch" }
    if ($name -match "^cu(dart|blas|blaslt|dnn|fft|pti|rand|solver|sparse).+\.dll$") { return "cuda-runtime" }
    if ($name -match "^nv(jitlink|rtc|tools|perf).+\.dll$") { return "cuda-runtime" }
    if ($name -eq "nvcuda.dll") { return "driver" }
    return ""
}

function New-AuditRow {
    param(
        [string]$ModuleName,
        [string]$Path,
        [string]$Origin,
        [string]$Kind
    )

    [pscustomobject]@{
        Module = $ModuleName
        Kind = $Kind
        Origin = $Origin
        Path = $Path
    }
}

$dumpbin = Resolve-DumpbinPath -PreferredPath $DumpbinPath
$repoRoot = Resolve-RepoRoot
$appMetadata = Get-AppPackageMetadata -RepoRoot $repoRoot -ManifestRelativePath "Stereo2Spatial\Stereo2Spatial\Package.Store.appxmanifest"

if ([string]::IsNullOrWhiteSpace($PackageName)) {
    $PackageName = $appMetadata.IdentityName
}

if ([string]::IsNullOrWhiteSpace($ExecutableName)) {
    $ExecutableName = $appMetadata.ExecutableName
}

$package = Get-AppxPackage -Name $PackageName
if (-not $package) {
    throw "Package '$PackageName' is not installed."
}

$installLocation = $package.InstallLocation
$exePath = Join-Path $installLocation $ExecutableName
if (-not (Test-Path -LiteralPath $exePath)) {
    throw "Executable '$ExecutableName' was not found under '$installLocation'."
}

$packageFiles = Get-ChildItem -LiteralPath $installLocation -File
$binaryFiles = $packageFiles | Where-Object { $_.Extension -in ".exe", ".dll" }
$packageIndex = @{}
foreach ($file in $packageFiles) {
    $packageIndex[$file.Name.ToLowerInvariant()] = $file.FullName
}

$staticDependents = foreach ($binary in $binaryFiles) {
    $deps = Get-StaticDependencies -Dumpbin $dumpbin -BinaryPath $binary.FullName
    foreach ($dependency in $deps) {
        [pscustomobject]@{
            Binary = $binary.Name
            Dependency = $dependency
            Packaged = $packageIndex.ContainsKey($dependency.ToLowerInvariant())
            Kind = Get-InterestingModuleKind -ModuleName $dependency
        }
    }
}

$process = Start-Process -FilePath $exePath -PassThru
$processName = [System.IO.Path]::GetFileNameWithoutExtension($ExecutableName)
$deadline = (Get-Date).AddSeconds($LaunchSeconds)
$runtimeModules = @()
$capturedProcess = $null

while ((Get-Date) -lt $deadline -and -not $runtimeModules) {
    Start-Sleep -Milliseconds 250

    $candidateIds = New-Object System.Collections.Generic.HashSet[int]
    $candidates = New-Object System.Collections.Generic.List[System.Diagnostics.Process]

    if ($process -and -not $process.HasExited -and $candidateIds.Add($process.Id)) {
        $livePrimary = Get-Process -Id $process.Id -ErrorAction SilentlyContinue
        if ($livePrimary) {
            $candidates.Add($livePrimary)
        }
    }

    $sameNameCandidates = Get-Process -Name $processName -ErrorAction SilentlyContinue
    foreach ($candidate in $sameNameCandidates) {
        if ($candidateIds.Add($candidate.Id)) {
            $candidates.Add($candidate)
        }
    }

    foreach ($candidate in $candidates | Sort-Object StartTime -Descending) {
        try {
            $modules = Get-Process -Id $candidate.Id -Module -ErrorAction Stop | Sort-Object ModuleName
            if ($modules) {
                $runtimeModules = $modules
                $capturedProcess = $candidate
                break
            }
        }
        catch {
            continue
        }
    }
}

if (-not $runtimeModules) {
    throw "Failed to capture runtime modules for '$ExecutableName' within $LaunchSeconds seconds."
}

if ($capturedProcess) {
    try {
        $stillRunning = Get-Process -Id $capturedProcess.Id -ErrorAction SilentlyContinue
        if ($stillRunning) {
            Stop-Process -Id $capturedProcess.Id -Force
        }
    }
    catch {
        Write-Verbose "Failed to stop the captured process after the dependency audit."
    }
}

$runtimeAudit = foreach ($module in $runtimeModules) {
    $path = $module.FileName
    $kind = Get-InterestingModuleKind -ModuleName $module.ModuleName
    if ([string]::IsNullOrWhiteSpace($kind)) {
        continue
    }

    if ($path.StartsWith($installLocation, [System.StringComparison]::OrdinalIgnoreCase)) {
        $origin = "package"
    }
    elseif ($path.StartsWith("C:\Windows\System32", [System.StringComparison]::OrdinalIgnoreCase)) {
        $origin = "system32"
    }
    elseif ($path.StartsWith("C:\Windows\System32\DriverStore", [System.StringComparison]::OrdinalIgnoreCase)) {
        $origin = "driverstore"
    }
    elseif ($path.StartsWith("C:\Windows", [System.StringComparison]::OrdinalIgnoreCase)) {
        $origin = "windows"
    }
    else {
        $origin = "external"
    }

    New-AuditRow -ModuleName $module.ModuleName -Path $path -Origin $origin -Kind $kind
}

$interestingStatic = $staticDependents | Where-Object { $_.Kind }
$missingPackaged = $interestingStatic | Where-Object { -not $_.Packaged }
$externalRuntime = $runtimeAudit | Where-Object { $_.Origin -eq "external" }

Write-Host ""
Write-Host "Package:" $package.PackageFullName
Write-Host "Install location:" $installLocation
Write-Host "Executable:" $exePath
Write-Host "dumpbin:" $dumpbin
Write-Host ""

Write-Host "Packaged CUDA / torch files:"
$packageFiles |
    Where-Object { Get-InterestingModuleKind -ModuleName $_.Name } |
    Sort-Object Name |
    Select-Object Name, Length |
    Format-Table -AutoSize

Write-Host ""
Write-Host "Static CUDA / torch dependents:"
$interestingStatic |
    Sort-Object Binary, Dependency |
    Select-Object Binary, Dependency, Packaged |
    Format-Table -AutoSize

Write-Host ""
Write-Host "Runtime CUDA / torch / driver modules:"
$runtimeAudit |
    Sort-Object Kind, Module |
    Format-Table -AutoSize

Write-Host ""
if ($missingPackaged) {
    Write-Warning "Some interesting static dependencies are not packaged."
    $missingPackaged |
        Sort-Object Binary, Dependency |
        Select-Object Binary, Dependency |
        Format-Table -AutoSize
}
else {
    Write-Host "All interesting static CUDA / torch dependencies found in the package."
}

if ($externalRuntime) {
    Write-Warning "Some interesting runtime modules loaded from outside the package and Windows system locations."
    $externalRuntime | Format-Table -AutoSize
}
else {
    Write-Host "No interesting runtime CUDA / torch modules loaded from outside the package or Windows."
}
