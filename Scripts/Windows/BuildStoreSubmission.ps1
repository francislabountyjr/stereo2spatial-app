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
. (Join-Path $PSScriptRoot "StoreSubmissionArtifacts.ps1")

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

function Assert-SafeBuildDirectory {
    param(
        [Parameter(Mandatory = $true)]
        [string]$RepoRoot,

        [Parameter(Mandatory = $true)]
        [string]$Path
    )

    $resolvedRepoRoot = [System.IO.Path]::GetFullPath($RepoRoot).TrimEnd("\")
    $resolvedPath = [System.IO.Path]::GetFullPath($Path).TrimEnd("\")
    $requiredPrefix = $resolvedRepoRoot + "\"
    if (-not $resolvedPath.StartsWith($requiredPrefix, [StringComparison]::OrdinalIgnoreCase)) {
        throw "Build directory '$resolvedPath' must remain under repo root '$resolvedRepoRoot'."
    }

    if ($resolvedPath -eq $resolvedRepoRoot) {
        throw "Refusing to use the repo root itself as a build directory."
    }

    return $resolvedPath
}

function Assert-SafeArtifactDirectory {
    param(
        [Parameter(Mandatory = $true)]
        [string]$Path,

        [Parameter(Mandatory = $true)]
        [string]$AllowedRoot,

        [Parameter(Mandatory = $true)]
        [string]$ExpectedLeaf
    )

    $resolvedPath = [System.IO.Path]::GetFullPath($Path).TrimEnd("\")
    $resolvedAllowedRoot = [System.IO.Path]::GetFullPath($AllowedRoot).TrimEnd("\")
    $resolvedParent = (Split-Path -Path $resolvedPath -Parent).TrimEnd("\")
    if (-not $resolvedParent.Equals(
            $resolvedAllowedRoot,
            [StringComparison]::OrdinalIgnoreCase)) {
        throw "Store output '$resolvedPath' must be a direct child of dedicated artifact root '$resolvedAllowedRoot'."
    }

    if ((Split-Path -Path $resolvedPath -Leaf) -cne $ExpectedLeaf) {
        throw "Store output '$resolvedPath' must use the requested version '$ExpectedLeaf' as its directory name."
    }

    return $resolvedPath
}

function Get-ArtifactRelativePath {
    param(
        [Parameter(Mandatory = $true)]
        [string]$Root,

        [Parameter(Mandatory = $true)]
        [string]$Path
    )

    $resolvedRoot = [System.IO.Path]::GetFullPath($Root).TrimEnd("\") + "\"
    $resolvedPath = [System.IO.Path]::GetFullPath($Path)
    if (-not $resolvedPath.StartsWith($resolvedRoot, [StringComparison]::OrdinalIgnoreCase)) {
        throw "Artifact '$resolvedPath' is outside staging root '$resolvedRoot'."
    }

    return $resolvedPath.Substring($resolvedRoot.Length)
}

function Get-SingleArtifact {
    param(
        [Parameter(Mandatory = $true)]
        [AllowEmptyCollection()]
        [object[]]$Artifacts,

        [Parameter(Mandatory = $true)]
        [string]$Description
    )

    if ($Artifacts.Count -ne 1) {
        throw "Expected exactly one $Description; found $($Artifacts.Count)."
    }

    return $Artifacts[0]
}

function New-StoreReleaseEvidence {
    param(
        [Parameter(Mandatory = $true)]
        [psobject]$ArtifactValidation,

        [Parameter(Mandatory = $true)]
        [string]$Configuration,

        [Parameter(Mandatory = $true)]
        [string]$Platform,

        [Parameter(Mandatory = $true)]
        [string]$GitRevision,

        [Parameter(Mandatory = $true)]
        [string]$UploadPackagePath,

        [Parameter(Mandatory = $true)]
        [string]$ValidatedPackagePath,

        [Parameter(Mandatory = $true)]
        [string]$SidecarPackagePath,

        [Parameter(Mandatory = $true)]
        [string]$SymbolPackagePath,

        [Parameter(Mandatory = $true)]
        [string]$OutputRoot
    )

    return [pscustomobject]@{
        generated_utc = [DateTime]::UtcNow.ToString("o")
        version = $ArtifactValidation.Version
        configuration = $Configuration
        platform = $Platform
        package_identity = $ArtifactValidation.IdentityName
        publisher = $ArtifactValidation.Publisher
        processor_architecture = $ArtifactValidation.ProcessorArchitecture
        package_family_name = $ArtifactValidation.PackageFamilyName
        git_revision = $GitRevision
        nested_entry_name = $ArtifactValidation.NestedEntryName
        nested_symbol_entry_name = $ArtifactValidation.NestedSymbolEntryName
        nested_symbol_sha256 = $ArtifactValidation.NestedSymbolPackageSha256
        msixupload_path = $UploadPackagePath
        msixupload_sha256 = $ArtifactValidation.UploadPackageSha256
        validated_msix_path = $ValidatedPackagePath
        validated_msix_sha256 = $ArtifactValidation.ValidatedPackageSha256
        msix_path = $SidecarPackagePath
        msix_sha256 = $ArtifactValidation.SidecarPackageSha256
        symbol_package_path = $SymbolPackagePath
        symbol_package_sha256 = $ArtifactValidation.SymbolPackageSha256
        output_root = $OutputRoot
    }
}

$repoRoot = Resolve-RepoRoot
$msbuild = Resolve-MSBuildPath -PreferredPath $MsBuildPath
$appMetadata = Get-AppPackageMetadata -RepoRoot $repoRoot -ManifestRelativePath "Stereo2Spatial\Stereo2Spatial\Package.Store.appxmanifest"
$storePolicy = Get-StoreSubmissionPolicy

if ($Platform -ne "x64") {
    throw "Stereo2Spatial Store submissions are currently supported for x64 only."
}

if ($Configuration -ne "Release") {
    throw "Stereo2Spatial Store submissions must be built from Release configuration."
}

Assert-VersionFormat -Value $Version

if ($appMetadata.IdentityName -cne [string]$storePolicy.IdentityName) {
    throw "Store manifest identity '$($appMetadata.IdentityName)' does not match immutable Store policy '$($storePolicy.IdentityName)'."
}

if ($appMetadata.Publisher -cne [string]$storePolicy.Publisher) {
    throw "Store manifest publisher '$($appMetadata.Publisher)' does not match immutable Store policy '$($storePolicy.Publisher)'."
}

$solutionPath = Join-Path $repoRoot "Stereo2Spatial\Stereo2Spatial.sln"
$projectPath = Join-Path $repoRoot "Stereo2Spatial\Stereo2Spatial\Stereo2Spatial.vcxproj"
$manifestPath = Join-Path $repoRoot "Stereo2Spatial\Stereo2Spatial\Package.Store.appxmanifest"
$storeAssociationPath = Join-Path $repoRoot "Stereo2Spatial\Stereo2Spatial\Package.StoreAssociation.xml"
$releaseGatePath = Join-Path $repoRoot "Scripts\Windows\RunReleaseGate.ps1"
$artifactRoot = Join-Path $repoRoot ".artifacts\store_submission"
$defaultOutputRoot = Join-Path $artifactRoot $Version
$resolvedOutputRoot = if ($OutputRoot) { $OutputRoot } else { $defaultOutputRoot }
if (-not [System.IO.Path]::IsPathRooted($resolvedOutputRoot)) {
    $resolvedOutputRoot = Join-Path $repoRoot $resolvedOutputRoot
}
$finalOutputRoot = Assert-SafeArtifactDirectory `
    -Path $resolvedOutputRoot `
    -AllowedRoot $artifactRoot `
    -ExpectedLeaf $Version
$outputParent = Split-Path -Path $finalOutputRoot -Parent
if (-not (Test-Path -LiteralPath $outputParent)) {
    New-Item -ItemType Directory -Path $outputParent -Force | Out-Null
}
$packageOutputRoot = ""
$backupOutputRoot = ""
$submissionOutputConfiguration = "ReleaseStoreSubmission"
$submissionBuildRoot = Assert-SafeBuildDirectory `
    -RepoRoot $repoRoot `
    -Path (Join-Path $repoRoot "Stereo2Spatial\$Platform\$submissionOutputConfiguration")
$summary = [System.Collections.Generic.List[string]]::new()
$releaseEvidence = $null
$stagingPublished = $false

if (-not (Test-Path -LiteralPath $storeAssociationPath)) {
    throw @"
Missing Store association file at:
  $storeAssociationPath

Run the Visual Studio Store association flow for the reserved Store listing first,
then rerun this script. The Store submission build intentionally refuses to proceed without
Package.StoreAssociation.xml so the repo cannot produce ambiguous pre-release artifacts.
"@
}

$submissionMutex = [System.Threading.Mutex]::new(
    $false,
    "Local\Stereo2Spatial.StoreSubmission")
$submissionMutexAcquired = $false
try {
    $submissionMutexAcquired = $submissionMutex.WaitOne(0)
}
catch [System.Threading.AbandonedMutexException] {
    $submissionMutexAcquired = $true
}
if (-not $submissionMutexAcquired) {
    $submissionMutex.Dispose()
    throw "Another Stereo2Spatial Store submission build is already running."
}

$originalManifestBytes = $null
try {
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

    $originalManifestBytes = [System.IO.File]::ReadAllBytes($manifestPath)
    $stagingOutputRoot = Join-Path `
        $outputParent `
    (".{0}.staging.{1}" -f (Split-Path -Path $finalOutputRoot -Leaf), [Guid]::NewGuid().ToString("N"))
    $packageOutputRoot = (New-Item -ItemType Directory -Path $stagingOutputRoot -Force).FullName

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

    Invoke-Step -Title "Reset isolated Store submission build output" -Action {
        if (Test-Path -LiteralPath $submissionBuildRoot) {
            Remove-Item -LiteralPath $submissionBuildRoot -Recurse -Force
        }
        $summary.Add("Isolated Store submission build output reset.")
    }

    Invoke-Step -Title "Build Store submission package" -Action {
        $msbuildArguments = @(
            $projectPath,
            "/t:Rebuild",
            "/p:Configuration=$Configuration",
            "/p:Platform=$Platform",
            "/p:PackageIdentityChannel=Store",
            "/p:BuildOutputConfigurationName=$submissionOutputConfiguration",
            "/p:GenerateAppxPackageOnBuild=true",
            "/p:UapAppxPackageBuildMode=StoreOnly",
            "/p:BuildAppxUploadPackageForUap=true",
            "/p:AppxPackageDir=$packageOutputRoot\",
            "/p:AppxBundle=Never",
            "/p:AppxBundlePlatforms=$Platform",
            "/p:AppxPackageSigningEnabled=false",
            "/p:CL_MPCount=1",
            "/p:UseMultiToolTask=false",
            "/p:MultiProcessorCompilation=false",
            "/m:1",
            "/v:minimal"
        )

        & $msbuild @msbuildArguments
        if ($LASTEXITCODE -ne 0) {
            throw "Store submission build failed."
        }

        $summary.Add("Store submission build passed.")
    }

    Invoke-Step -Title "Validate and publish Store artifacts" -Action {
        $uploadPackage = Get-SingleArtifact `
            -Artifacts @(Get-ChildItem -LiteralPath $packageOutputRoot -Filter *.msixupload -File) `
            -Description ".msixupload at the staging root"
        $packages = @(Get-ChildItem -LiteralPath $packageOutputRoot -Filter *.msix -File -Recurse | Where-Object {
                $_.FullName -notmatch '[\\/]Dependencies[\\/]'
            })
        $package = Get-SingleArtifact -Artifacts $packages -Description "standalone application .msix"
        $symbolPackage = Get-SingleArtifact `
            -Artifacts @(Get-ChildItem -LiteralPath $packageOutputRoot -Filter *.appxsym -File -Recurse) `
            -Description ".appxsym symbol package"

        $validatedPackagePath = Join-Path `
        (Join-Path $packageOutputRoot "Validated") `
            $uploadPackage.BaseName.Replace(".msix", "")
        if ([System.IO.Path]::GetExtension($validatedPackagePath) -ne ".msix") {
            $validatedPackagePath += ".msix"
        }

        $artifactValidation = Confirm-StoreSubmissionArtifacts `
            -UploadPackagePath $uploadPackage.FullName `
            -ValidatedPackagePath $validatedPackagePath `
            -SidecarPackagePath $package.FullName `
            -SymbolPackagePath $symbolPackage.FullName `
            -Policy $storePolicy `
            -ExpectedVersion $Version

        $uploadRelativePath = Get-ArtifactRelativePath -Root $packageOutputRoot -Path $artifactValidation.UploadPackagePath
        $validatedRelativePath = Get-ArtifactRelativePath -Root $packageOutputRoot -Path $artifactValidation.ValidatedPackagePath
        $packageRelativePath = Get-ArtifactRelativePath -Root $packageOutputRoot -Path $artifactValidation.SidecarPackagePath
        $symbolRelativePath = Get-ArtifactRelativePath -Root $packageOutputRoot -Path $artifactValidation.SymbolPackagePath

        $gitRevision = Resolve-GitRevision -RepoRoot $repoRoot
        $stagingEvidencePath = Join-Path $packageOutputRoot "release_evidence.json"
        $stagingEvidence = New-StoreReleaseEvidence `
            -ArtifactValidation $artifactValidation `
            -Configuration $Configuration `
            -Platform $Platform `
            -GitRevision $gitRevision `
            -UploadPackagePath $artifactValidation.UploadPackagePath `
            -ValidatedPackagePath $artifactValidation.ValidatedPackagePath `
            -SidecarPackagePath $artifactValidation.SidecarPackagePath `
            -SymbolPackagePath $artifactValidation.SymbolPackagePath `
            -OutputRoot $packageOutputRoot
        $stagingEvidence | ConvertTo-Json -Depth 4 |
            Set-Content -LiteralPath $stagingEvidencePath -Encoding UTF8
        $null = Confirm-StoreSubmissionEvidence `
            -EvidencePath $stagingEvidencePath `
            -Policy $storePolicy

        $script:backupOutputRoot = Join-Path `
            $outputParent `
        (".{0}.backup.{1}" -f (Split-Path -Path $finalOutputRoot -Leaf), [Guid]::NewGuid().ToString("N"))
        try {
            if (Test-Path -LiteralPath $finalOutputRoot) {
                Move-Item -LiteralPath $finalOutputRoot -Destination $backupOutputRoot
            }

            Move-Item -LiteralPath $packageOutputRoot -Destination $finalOutputRoot
            $script:stagingPublished = $true

            $finalUploadPackagePath = Join-Path $finalOutputRoot $uploadRelativePath
            $finalValidatedPackagePath = Join-Path $finalOutputRoot $validatedRelativePath
            $finalPackagePath = Join-Path $finalOutputRoot $packageRelativePath
            $finalSymbolPackagePath = Join-Path $finalOutputRoot $symbolRelativePath
            $releaseEvidencePath = Join-Path $finalOutputRoot "release_evidence.json"
            $releaseEvidence = New-StoreReleaseEvidence `
                -ArtifactValidation $artifactValidation `
                -Configuration $Configuration `
                -Platform $Platform `
                -GitRevision $gitRevision `
                -UploadPackagePath $finalUploadPackagePath `
                -ValidatedPackagePath $finalValidatedPackagePath `
                -SidecarPackagePath $finalPackagePath `
                -SymbolPackagePath $finalSymbolPackagePath `
                -OutputRoot $finalOutputRoot
            $releaseEvidence | ConvertTo-Json -Depth 4 |
                Set-Content -LiteralPath $releaseEvidencePath -Encoding UTF8
            $null = Confirm-StoreSubmissionEvidence `
                -EvidencePath $releaseEvidencePath `
                -Policy $storePolicy

        }
        catch {
            if (Test-Path -LiteralPath $backupOutputRoot) {
                if (Test-Path -LiteralPath $finalOutputRoot) {
                    Remove-Item -LiteralPath $finalOutputRoot -Recurse -Force
                }
                Move-Item -LiteralPath $backupOutputRoot -Destination $finalOutputRoot
                $script:backupOutputRoot = ""
                $script:stagingPublished = $false
            }
            elseif ($stagingPublished -and (Test-Path -LiteralPath $finalOutputRoot)) {
                Remove-Item -LiteralPath $finalOutputRoot -Recurse -Force
                $script:stagingPublished = $false
            }
            throw
        }

        if (Test-Path -LiteralPath $backupOutputRoot) {
            try {
                Remove-Item -LiteralPath $backupOutputRoot -Recurse -Force
            }
            catch {
                Write-Warning "Validated Store artifacts were published, but the previous artifact backup could not be removed from '$backupOutputRoot': $($_.Exception.Message)"
            }
        }
        $script:backupOutputRoot = ""

        $summary.Add("Nested Store upload identity validated as $($artifactValidation.IdentityName) $($artifactValidation.Version) $($artifactValidation.ProcessorArchitecture).")
        $summary.Add("MSIX upload package: $finalUploadPackagePath")
        $summary.Add("WACK package extracted from upload: $finalValidatedPackagePath")
        $summary.Add("Standalone MSIX package: $finalPackagePath")
        $summary.Add("Symbol package: $finalSymbolPackagePath")
        $summary.Add("Release evidence manifest: $releaseEvidencePath")
    }
}
finally {
    try {
        if ($null -ne $originalManifestBytes) {
            [System.IO.File]::WriteAllBytes($manifestPath, $originalManifestBytes)
        }

        if (-not $stagingPublished -and
            -not [string]::IsNullOrWhiteSpace($packageOutputRoot) -and
            (Test-Path -LiteralPath $packageOutputRoot)) {
            Remove-Item -LiteralPath $packageOutputRoot -Recurse -Force
        }

        if (-not $stagingPublished -and
            -not [string]::IsNullOrWhiteSpace($backupOutputRoot) -and
            (Test-Path -LiteralPath $backupOutputRoot)) {
            if (Test-Path -LiteralPath $finalOutputRoot) {
                Remove-Item -LiteralPath $finalOutputRoot -Recurse -Force
            }
            Move-Item -LiteralPath $backupOutputRoot -Destination $finalOutputRoot
        }
    }
    finally {
        if ($submissionMutexAcquired) {
            $submissionMutex.ReleaseMutex()
        }
        $submissionMutex.Dispose()
    }
}

Write-Host ""
Write-Host "Stereo2Spatial Store submission build complete."
Write-Host "Summary:"
$summary | ForEach-Object { Write-Host " - $_" }
