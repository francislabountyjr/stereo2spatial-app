param(
    [Parameter(Mandatory = $true)]
    [string]$Version,
    [string]$MsBuildPath = "",
    [string]$Platform = "x64",
    [string]$Configuration = "Release",
    [string]$OutputRoot = "",
    [switch]$SkipReleaseGate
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
        "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\amd64\MSBuild.exe",
        "C:\Program Files\Microsoft Visual Studio\18\Professional\MSBuild\Current\Bin\amd64\MSBuild.exe",
        "C:\Program Files\Microsoft Visual Studio\18\Enterprise\MSBuild\Current\Bin\amd64\MSBuild.exe",
        "C:\Program Files\Microsoft Visual Studio\17\Community\MSBuild\Current\Bin\amd64\MSBuild.exe",
        "C:\Program Files\Microsoft Visual Studio\17\Professional\MSBuild\Current\Bin\amd64\MSBuild.exe",
        "C:\Program Files\Microsoft Visual Studio\17\Enterprise\MSBuild\Current\Bin\amd64\MSBuild.exe"
    )

    foreach ($candidatePath in $candidatePaths) {
        if (Test-Path -LiteralPath $candidatePath) {
            return $candidatePath
        }
    }

    throw "MSBuild.exe not found. Pass -MsBuildPath explicitly."
}

function Assert-VersionFormat {
    param([string]$Value)

    if ($Value -notmatch '^\d+\.\d+\.\d+\.\d+$') {
        throw "Version '$Value' is invalid. Use the Windows package format Major.Minor.Build.Revision."
    }

    foreach ($part in $Value.Split('.')) {
        $number = [int]$part
        if ($number -lt 0 -or $number -gt 65535) {
            throw "Version '$Value' is invalid. Each segment must be between 0 and 65535."
        }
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

function Resolve-GitRevision {
    param([string]$RepoRoot)

    $gitCommand = Get-Command git.exe -ErrorAction SilentlyContinue
    if (-not $gitCommand) {
        return ""
    }

    try {
        $revision = & $gitCommand.Source -C $RepoRoot rev-parse HEAD 2>$null
    }
    catch {
        return ""
    }

    if ($LASTEXITCODE -ne 0) {
        return ""
    }

    return ($revision | Select-Object -First 1).Trim()
}

$repoRoot = Resolve-RepoRoot
$msbuild = Resolve-MSBuildPath -PreferredPath $MsBuildPath
$appMetadata = Get-AppPackageMetadata -RepoRoot $repoRoot -ManifestRelativePath "Stereo2Spatial\Stereo2Spatial\Package.Store.appxmanifest"

if ($Platform -ne "x64") {
    throw "Stereo2Spatial Store submissions are currently supported for x64 only."
}

if ($Configuration -ne "Release") {
    throw "Stereo2Spatial Store submissions must be built from Release configuration."
}

Assert-VersionFormat -Value $Version

$solutionPath = Join-Path $repoRoot "Stereo2Spatial\Stereo2Spatial.sln"
$projectPath = Join-Path $repoRoot "Stereo2Spatial\Stereo2Spatial\Stereo2Spatial.vcxproj"
$manifestPath = Join-Path $repoRoot "Stereo2Spatial\Stereo2Spatial\Package.Store.appxmanifest"
$storeAssociationPath = Join-Path $repoRoot "Stereo2Spatial\Stereo2Spatial\Package.StoreAssociation.xml"
$releaseGatePath = Join-Path $repoRoot "Scripts\Windows\RunReleaseGate.ps1"
$defaultOutputRoot = Join-Path $repoRoot ".artifacts\store_submission\$Version"
$resolvedOutputRoot = if ($OutputRoot) { $OutputRoot } else { $defaultOutputRoot }
if (-not [System.IO.Path]::IsPathRooted($resolvedOutputRoot)) {
    $resolvedOutputRoot = Join-Path $repoRoot $resolvedOutputRoot
}

if (Test-Path -LiteralPath $resolvedOutputRoot) {
    Remove-Item -LiteralPath $resolvedOutputRoot -Recurse -Force
}

$packageOutputRoot = (Resolve-Path -LiteralPath (New-Item -ItemType Directory -Path $resolvedOutputRoot -Force)).Path
$summary = [System.Collections.Generic.List[string]]::new()
$releaseEvidence = $null

if (-not (Test-Path -LiteralPath $storeAssociationPath)) {
    throw @"
Missing Store association file at:
  $storeAssociationPath

Run the Visual Studio Store association flow for the reserved Store listing first,
then rerun this script. The Store submission build intentionally refuses to proceed without
Package.StoreAssociation.xml so the repo cannot produce ambiguous pre-release artifacts.
"@
}

[xml]$manifestXml = Get-Content -LiteralPath $manifestPath -Raw
$identityNode = $manifestXml.Package.Identity
if ($null -eq $identityNode) {
    throw "Package.Store.appxmanifest is missing the Identity node."
}

if ([string]::IsNullOrWhiteSpace($appMetadata.IdentityName)) {
    throw "Package.Store.appxmanifest is missing the package identity name."
}

if ([string]::IsNullOrWhiteSpace($appMetadata.Publisher)) {
    throw "Package.Store.appxmanifest is missing the package publisher."
}

$originalManifest = Get-Content -LiteralPath $manifestPath -Raw

try {
    Invoke-Step -Title "Restore solution dependencies" -Action {
        & $msbuild $solutionPath /t:Restore /p:RestorePackagesConfig=true /v:minimal
        if ($LASTEXITCODE -ne 0) {
            throw "Solution restore failed."
        }

        $summary.Add("Solution restore passed.")
    }

    if (-not $SkipReleaseGate) {
        Invoke-Step -Title "Run release gate" -Action {
            & powershell -ExecutionPolicy Bypass -File $releaseGatePath
            if ($LASTEXITCODE -ne 0) {
                throw "Release gate failed."
            }

            $summary.Add("Release gate passed.")
        }
    }

    Invoke-Step -Title "Stamp Store submission manifest version" -Action {
        $identityNode.Version = $Version
        $manifestXml.Save($manifestPath)
        $summary.Add("Manifest version stamped to $Version for this Store submission build.")
    }

    Invoke-Step -Title "Build Store submission package" -Action {
        $msbuildArguments = @(
            $projectPath,
            "/p:Configuration=$Configuration",
            "/p:Platform=$Platform",
            "/p:PackageIdentityChannel=Store",
            "/p:GenerateAppxPackageOnBuild=true",
            "/p:UapAppxPackageBuildMode=StoreOnly",
            "/p:BuildAppxUploadPackageForUap=true",
            "/p:AppxPackageDir=$packageOutputRoot\",
            "/p:AppxBundle=Never",
            "/p:AppxBundlePlatforms=$Platform",
            "/p:AppxPackageSigningEnabled=false",
            "/v:minimal"
        )

        & $msbuild @msbuildArguments
        if ($LASTEXITCODE -ne 0) {
            throw "Store submission build failed."
        }

        $summary.Add("Store submission build passed.")
    }

    Invoke-Step -Title "Resolve Store artifacts" -Action {
        $uploadPackage = Get-ChildItem -Path $packageOutputRoot -Filter *.msixupload -Recurse -ErrorAction SilentlyContinue | Sort-Object LastWriteTimeUtc -Descending | Select-Object -First 1
        $package = Get-ChildItem -Path $packageOutputRoot -Filter *.msix -Recurse -ErrorAction SilentlyContinue | Sort-Object LastWriteTimeUtc -Descending | Select-Object -First 1
        $symbolPackage = Get-ChildItem -Path $packageOutputRoot -Filter *.appxsym -Recurse -ErrorAction SilentlyContinue | Sort-Object LastWriteTimeUtc -Descending | Select-Object -First 1

        if (-not $uploadPackage) {
            throw "No .msixupload artifact was produced under '$packageOutputRoot'."
        }

        if (-not $symbolPackage) {
            throw "No .appxsym symbol package was produced under '$packageOutputRoot'. Store submissions must retain symbols for post-release crash triage."
        }

        $summary.Add("MSIX upload package: $($uploadPackage.FullName)")
        if ($package) {
            $summary.Add("MSIX package: $($package.FullName)")
        }
        else {
            $summary.Add("MSIX package not found under output root.")
        }
        $summary.Add("Symbol package: $($symbolPackage.FullName)")

        $releaseEvidencePath = Join-Path $packageOutputRoot "release_evidence.json"
        $releaseEvidence = [pscustomobject]@{
            generated_utc = [DateTime]::UtcNow.ToString("o")
            version = $Version
            configuration = $Configuration
            platform = $Platform
            package_identity = $appMetadata.IdentityName
            publisher = $appMetadata.Publisher
            git_revision = Resolve-GitRevision -RepoRoot $repoRoot
            msixupload_path = $uploadPackage.FullName
            msix_path = if ($package) { $package.FullName } else { "" }
            symbol_package_path = $symbolPackage.FullName
            output_root = $packageOutputRoot
        }
        $releaseEvidence | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath $releaseEvidencePath -Encoding UTF8
        $summary.Add("Release evidence manifest: $releaseEvidencePath")
    }
}
finally {
    [System.IO.File]::WriteAllText(
        $manifestPath,
        $originalManifest,
        [System.Text.UTF8Encoding]::new($true))
}

Write-Host ""
Write-Host "Stereo2Spatial Store submission build complete."
Write-Host "Summary:"
$summary | ForEach-Object { Write-Host " - $_" }
