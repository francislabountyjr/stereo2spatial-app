param(
    [switch]$ForceDownload,
    [switch]$VerifyOnly
)

$ErrorActionPreference = "Stop"
$ProgressPreference = "SilentlyContinue"

$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\\..")).Path
$manifestPath = Join-Path $repoRoot "ThirdParty\\Runtime\\Windows\\LibTorchCu130.json"
$manifest = Get-Content -Raw $manifestPath | ConvertFrom-Json

function Ensure-ParentDirectory {
    param(
        [Parameter(Mandatory = $true)]
        [string]$Path
    )

    $parent = Split-Path -Parent $Path
    if (-not (Test-Path $parent)) {
        New-Item -ItemType Directory -Force -Path $parent | Out-Null
    }
}

function Get-RepoPath {
    param(
        [Parameter(Mandatory = $true)]
        [string]$RelativePath
    )

    return [System.IO.Path]::GetFullPath((Join-Path $repoRoot $RelativePath))
}

function Verify-Hash {
    param(
        [Parameter(Mandatory = $true)]
        [string]$Path,
        [Parameter(Mandatory = $true)]
        [string]$ExpectedSha256
    )

    $actual = (Get-FileHash -Algorithm SHA256 $Path).Hash.ToUpperInvariant()
    if ($actual -ne $ExpectedSha256.ToUpperInvariant()) {
        throw "SHA256 mismatch for $Path. Expected $ExpectedSha256, got $actual."
    }
}

foreach ($artifact in $manifest.artifacts) {
    $targetPath = Get-RepoPath $artifact.target
    Ensure-ParentDirectory -Path $targetPath

    $download = $ForceDownload -or -not (Test-Path $targetPath)
    if ($download -and $VerifyOnly) {
        throw "Vendored runtime artifact '$($artifact.name)' is missing at '$targetPath'. Provision dependencies before running hermetic gates."
    }
    if (-not $download) {
        try {
            Verify-Hash -Path $targetPath -ExpectedSha256 $artifact.sha256
        }
        catch {
            if ($VerifyOnly) {
                throw
            }
            $download = $true
        }
    }

    if ($download) {
        Invoke-WebRequest -UseBasicParsing -Uri $artifact.url -OutFile $targetPath
        Verify-Hash -Path $targetPath -ExpectedSha256 $artifact.sha256
    }
}

$extractRoot = Get-RepoPath $manifest.libtorch.extract_root
$libtorchRoot = Get-RepoPath $manifest.libtorch.root
$archivePath = Get-RepoPath (($manifest.artifacts | Where-Object { $_.name -eq "libtorch" }).target)
$needsExtract = $ForceDownload -or -not (Test-Path $libtorchRoot)
if ($needsExtract -and $VerifyOnly) {
    throw "Vendored LibTorch is not extracted at '$libtorchRoot'. Provision dependencies before running hermetic gates."
}

if (-not $needsExtract) {
    foreach ($relativePath in $manifest.libtorch.required_paths) {
        if (-not (Test-Path (Join-Path $libtorchRoot $relativePath))) {
            if ($VerifyOnly) {
                throw "Vendored LibTorch is incomplete. Missing $relativePath under $libtorchRoot."
            }
            $needsExtract = $true
            break
        }
    }
}

if ($needsExtract) {
    if (Test-Path $libtorchRoot) {
        Remove-Item -Recurse -Force $libtorchRoot
    }
    Expand-Archive -Path $archivePath -DestinationPath $extractRoot -Force
}

foreach ($relativePath in $manifest.libtorch.required_paths) {
    $fullPath = Join-Path $libtorchRoot $relativePath
    if (-not (Test-Path $fullPath)) {
        throw "Vendored LibTorch is incomplete. Missing $relativePath under $libtorchRoot."
    }
}

Write-Host "Vendored runtime is ready at $libtorchRoot"
