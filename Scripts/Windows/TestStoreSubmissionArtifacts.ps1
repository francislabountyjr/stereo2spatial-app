param()

$ErrorActionPreference = "Stop"

. (Join-Path $PSScriptRoot "StoreSubmissionArtifacts.ps1")
. (Join-Path $PSScriptRoot "AppPackageMetadata.ps1")

Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem

function Add-ZipFileEntry {
    param(
        [Parameter(Mandatory = $true)]
        [System.IO.Compression.ZipArchive]$Archive,

        [Parameter(Mandatory = $true)]
        [string]$SourcePath,

        [Parameter(Mandatory = $true)]
        [string]$EntryName
    )

    $entry = $Archive.CreateEntry($EntryName, [System.IO.Compression.CompressionLevel]::NoCompression)
    $source = [System.IO.File]::OpenRead($SourcePath)
    try {
        $destination = $entry.Open()
        try {
            $source.CopyTo($destination)
        }
        finally {
            $destination.Dispose()
        }
    }
    finally {
        $source.Dispose()
    }
}

function New-FixturePackage {
    param(
        [Parameter(Mandatory = $true)]
        [string]$Path,

        [Parameter(Mandatory = $true)]
        [string]$IdentityName,

        [Parameter(Mandatory = $true)]
        [string]$Publisher,

        [Parameter(Mandatory = $true)]
        [string]$Version,

        [Parameter(Mandatory = $true)]
        [string]$ProcessorArchitecture,

        [string]$Payload = "fixture"
    )

    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $archive = [System.IO.Compression.ZipFile]::Open(
        $Path,
        [System.IO.Compression.ZipArchiveMode]::Create)
    try {
        $manifestEntry = $archive.CreateEntry("AppxManifest.xml")
        $writer = [System.IO.StreamWriter]::new(
            $manifestEntry.Open(),
            [System.Text.UTF8Encoding]::new($false))
        try {
            $writer.Write(@"
<Package xmlns="http://schemas.microsoft.com/appx/manifest/foundation/windows10">
  <Identity Name="$IdentityName" Publisher="$Publisher" Version="$Version" ProcessorArchitecture="$ProcessorArchitecture" />
</Package>
"@)
        }
        finally {
            $writer.Dispose()
        }

        $payloadEntry = $archive.CreateEntry("fixture.txt")
        $payloadWriter = [System.IO.StreamWriter]::new($payloadEntry.Open())
        try {
            $payloadWriter.Write($Payload)
        }
        finally {
            $payloadWriter.Dispose()
        }
    }
    finally {
        $archive.Dispose()
    }
}

function New-FixtureUpload {
    param(
        [Parameter(Mandatory = $true)]
        [string]$Path,

        [Parameter(Mandatory = $true)]
        [AllowEmptyCollection()]
        [string[]]$PackagePaths,

        [Parameter(Mandatory = $true)]
        [string]$SymbolPath
    )

    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $archive = [System.IO.Compression.ZipFile]::Open(
        $Path,
        [System.IO.Compression.ZipArchiveMode]::Create)
    try {
        foreach ($packagePath in $PackagePaths) {
            Add-ZipFileEntry `
                -Archive $archive `
                -SourcePath $packagePath `
                -EntryName ([System.IO.Path]::GetFileName($packagePath))
        }
        Add-ZipFileEntry -Archive $archive -SourcePath $SymbolPath -EntryName "fixture.appxsym"
    }
    finally {
        $archive.Dispose()
    }
}

function Confirm-Throws {
    param(
        [Parameter(Mandatory = $true)]
        [scriptblock]$Action,

        [Parameter(Mandatory = $true)]
        [string]$ExpectedPattern
    )

    $exception = $null
    try {
        & $Action
    }
    catch {
        $exception = $_
    }

    if (-not $exception) {
        throw "Expected action to fail with pattern '$ExpectedPattern'."
    }

    if ($exception.Exception.Message -notmatch $ExpectedPattern) {
        throw "Expected failure matching '$ExpectedPattern', received '$($exception.Exception.Message)'."
    }
}

function Confirm-FileContainsLiteral {
    param(
        [Parameter(Mandatory = $true)]
        [string]$Path,

        [Parameter(Mandatory = $true)]
        [string]$ExpectedText
    )

    $content = Get-Content -LiteralPath $Path -Raw
    if ($content.IndexOf($ExpectedText, [StringComparison]::Ordinal) -lt 0) {
        throw "Release contract file '$Path' is missing required text '$ExpectedText'."
    }
}

function Confirm-FileExcludesLiteral {
    param(
        [Parameter(Mandatory = $true)]
        [string]$Path,

        [Parameter(Mandatory = $true)]
        [string]$ForbiddenText
    )

    $content = Get-Content -LiteralPath $Path -Raw
    if ($content.IndexOf($ForbiddenText, [StringComparison]::Ordinal) -ge 0) {
        throw "Release contract file '$Path' contains forbidden text '$ForbiddenText'."
    }
}

$policy = Get-StoreSubmissionPolicy
$pinnedPolicy = @{
    IdentityName = "FrancisLaBounty.Stereo2Spatial"
    Publisher = "CN=2E180151-7C05-4C4F-9A3F-B91E5501047E"
    PackageFamilyName = "FrancisLaBounty.Stereo2Spatial_34xvevtvyxsjy"
    ProcessorArchitecture = "x64"
}
foreach ($field in $pinnedPolicy.Keys) {
    if ([string]$policy[$field] -cne [string]$pinnedPolicy[$field]) {
        throw "Store policy '$field' is '$($policy[$field])'; expected pinned value '$($pinnedPolicy[$field])'."
    }
}

$fixtureRoot = Join-Path `
([System.IO.Path]::GetTempPath()) `
("Stereo2Spatial.StoreArtifacts.{0}" -f [Guid]::NewGuid().ToString("N"))
New-Item -ItemType Directory -Path $fixtureRoot -Force | Out-Null

try {
    $symbolPath = Join-Path $fixtureRoot "fixture.appxsym"
    [System.IO.File]::WriteAllText($symbolPath, "symbols")

    $productionPackage = Join-Path $fixtureRoot "production.msix"
    New-FixturePackage `
        -Path $productionPackage `
        -IdentityName ([string]$policy.IdentityName) `
        -Publisher ([string]$policy.Publisher) `
        -Version "2.0.0.0" `
        -ProcessorArchitecture ([string]$policy.ProcessorArchitecture)

    $validUpload = Join-Path $fixtureRoot "valid.msixupload"
    New-FixtureUpload `
        -Path $validUpload `
        -PackagePaths @($productionPackage) `
        -SymbolPath $symbolPath
    $validatedPackage = Join-Path $fixtureRoot "validated.msix"
    $validation = Confirm-StoreSubmissionArtifacts `
        -UploadPackagePath $validUpload `
        -ValidatedPackagePath $validatedPackage `
        -SidecarPackagePath $productionPackage `
        -SymbolPackagePath $symbolPath `
        -Policy $policy `
        -ExpectedVersion "2.0.0.0"
    if ($validation.IdentityName -cne [string]$policy.IdentityName) {
        throw "Valid fixture returned the wrong identity."
    }

    $ciPackage = Join-Path $fixtureRoot "ci.msix"
    New-FixturePackage `
        -Path $ciPackage `
        -IdentityName "Stereo2Spatial.CI" `
        -Publisher ([string]$policy.Publisher) `
        -Version "2.0.0.0" `
        -ProcessorArchitecture ([string]$policy.ProcessorArchitecture)
    $ciUpload = Join-Path $fixtureRoot "ci.msixupload"
    New-FixtureUpload -Path $ciUpload -PackagePaths @($ciPackage) -SymbolPath $symbolPath
    Confirm-Throws `
        -ExpectedPattern "invalid identity name" `
        -Action {
        $null = Confirm-StoreSubmissionArtifacts `
            -UploadPackagePath $ciUpload `
            -ValidatedPackagePath (Join-Path $fixtureRoot "ci-validated.msix") `
            -SidecarPackagePath $productionPackage `
            -SymbolPackagePath $symbolPath `
            -Policy $policy `
            -ExpectedVersion "2.0.0.0"
    }

    $wrongPublisherPackage = Join-Path $fixtureRoot "wrong-publisher.msix"
    New-FixturePackage `
        -Path $wrongPublisherPackage `
        -IdentityName ([string]$policy.IdentityName) `
        -Publisher "CN=Wrong Publisher" `
        -Version "2.0.0.0" `
        -ProcessorArchitecture ([string]$policy.ProcessorArchitecture)
    $wrongPublisherUpload = Join-Path $fixtureRoot "wrong-publisher.msixupload"
    New-FixtureUpload `
        -Path $wrongPublisherUpload `
        -PackagePaths @($wrongPublisherPackage) `
        -SymbolPath $symbolPath
    Confirm-Throws `
        -ExpectedPattern "invalid publisher" `
        -Action {
        $null = Confirm-StoreSubmissionArtifacts `
            -UploadPackagePath $wrongPublisherUpload `
            -ValidatedPackagePath (Join-Path $fixtureRoot "wrong-publisher-validated.msix") `
            -Policy $policy `
            -ExpectedVersion "2.0.0.0"
    }

    $wrongArchitecturePackage = Join-Path $fixtureRoot "wrong-architecture.msix"
    New-FixturePackage `
        -Path $wrongArchitecturePackage `
        -IdentityName ([string]$policy.IdentityName) `
        -Publisher ([string]$policy.Publisher) `
        -Version "2.0.0.0" `
        -ProcessorArchitecture "arm64"
    $wrongArchitectureUpload = Join-Path $fixtureRoot "wrong-architecture.msixupload"
    New-FixtureUpload `
        -Path $wrongArchitectureUpload `
        -PackagePaths @($wrongArchitecturePackage) `
        -SymbolPath $symbolPath
    Confirm-Throws `
        -ExpectedPattern "invalid processor architecture" `
        -Action {
        $null = Confirm-StoreSubmissionArtifacts `
            -UploadPackagePath $wrongArchitectureUpload `
            -ValidatedPackagePath (Join-Path $fixtureRoot "wrong-architecture-validated.msix") `
            -Policy $policy `
            -ExpectedVersion "2.0.0.0"
    }

    $wrongVersionPackage = Join-Path $fixtureRoot "wrong-version.msix"
    New-FixturePackage `
        -Path $wrongVersionPackage `
        -IdentityName ([string]$policy.IdentityName) `
        -Publisher ([string]$policy.Publisher) `
        -Version "1.0.0.0" `
        -ProcessorArchitecture ([string]$policy.ProcessorArchitecture)
    $wrongVersionUpload = Join-Path $fixtureRoot "wrong-version.msixupload"
    New-FixtureUpload `
        -Path $wrongVersionUpload `
        -PackagePaths @($wrongVersionPackage) `
        -SymbolPath $symbolPath
    Confirm-Throws `
        -ExpectedPattern "invalid version" `
        -Action {
        $null = Confirm-StoreSubmissionArtifacts `
            -UploadPackagePath $wrongVersionUpload `
            -ValidatedPackagePath (Join-Path $fixtureRoot "wrong-version-validated.msix") `
            -Policy $policy `
            -ExpectedVersion "2.0.0.0"
    }

    $emptyUpload = Join-Path $fixtureRoot "empty.msixupload"
    New-FixtureUpload -Path $emptyUpload -PackagePaths @() -SymbolPath $symbolPath
    Confirm-Throws `
        -ExpectedPattern "exactly one nested" `
        -Action {
        $null = Export-StoreUploadPackage `
            -UploadPackagePath $emptyUpload `
            -DestinationPackagePath (Join-Path $fixtureRoot "empty-validated.msix")
    }

    $secondPackage = Join-Path $fixtureRoot "second.msix"
    New-FixturePackage `
        -Path $secondPackage `
        -IdentityName ([string]$policy.IdentityName) `
        -Publisher ([string]$policy.Publisher) `
        -Version "2.0.0.0" `
        -ProcessorArchitecture ([string]$policy.ProcessorArchitecture) `
        -Payload "second"
    $multipleUpload = Join-Path $fixtureRoot "multiple.msixupload"
    New-FixtureUpload `
        -Path $multipleUpload `
        -PackagePaths @($productionPackage, $secondPackage) `
        -SymbolPath $symbolPath
    Confirm-Throws `
        -ExpectedPattern "exactly one nested" `
        -Action {
        $null = Export-StoreUploadPackage `
            -UploadPackagePath $multipleUpload `
            -DestinationPackagePath (Join-Path $fixtureRoot "multiple-validated.msix")
    }

    $bundlePackage = Join-Path $fixtureRoot "unexpected.msixbundle"
    New-FixturePackage `
        -Path $bundlePackage `
        -IdentityName ([string]$policy.IdentityName) `
        -Publisher ([string]$policy.Publisher) `
        -Version "2.0.0.0" `
        -ProcessorArchitecture ([string]$policy.ProcessorArchitecture)
    $mixedUpload = Join-Path $fixtureRoot "mixed.msixupload"
    New-FixtureUpload `
        -Path $mixedUpload `
        -PackagePaths @($productionPackage, $bundlePackage) `
        -SymbolPath $symbolPath
    Confirm-Throws `
        -ExpectedPattern "no other package payloads" `
        -Action {
        $null = Export-StoreUploadPackage `
            -UploadPackagePath $mixedUpload `
            -DestinationPackagePath (Join-Path $fixtureRoot "mixed-validated.msix")
    }

    $differentSymbolPath = Join-Path $fixtureRoot "different.appxsym"
    [System.IO.File]::WriteAllText($differentSymbolPath, "different symbols")
    Confirm-Throws `
        -ExpectedPattern "does not match standalone symbol package" `
        -Action {
        $null = Confirm-StoreSubmissionArtifacts `
            -UploadPackagePath $validUpload `
            -ValidatedPackagePath (Join-Path $fixtureRoot "symbol-mismatch-validated.msix") `
            -SymbolPackagePath $differentSymbolPath `
            -Policy $policy `
            -ExpectedVersion "2.0.0.0"
    }

    $evidencePath = Join-Path $fixtureRoot "release_evidence.json"
    [pscustomobject]@{
        version = $validation.Version
        package_identity = $validation.IdentityName
        publisher = $validation.Publisher
        processor_architecture = $validation.ProcessorArchitecture
        package_family_name = $validation.PackageFamilyName
        nested_entry_name = $validation.NestedEntryName
        nested_symbol_entry_name = $validation.NestedSymbolEntryName
        nested_symbol_sha256 = $validation.NestedSymbolPackageSha256
        msixupload_path = $validation.UploadPackagePath
        msixupload_sha256 = $validation.UploadPackageSha256
        validated_msix_path = $validation.ValidatedPackagePath
        validated_msix_sha256 = $validation.ValidatedPackageSha256
        msix_path = $validation.SidecarPackagePath
        msix_sha256 = $validation.SidecarPackageSha256
        symbol_package_path = $validation.SymbolPackagePath
        symbol_package_sha256 = $validation.SymbolPackageSha256
    } | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath $evidencePath -Encoding UTF8
    $null = Confirm-StoreSubmissionEvidence -EvidencePath $evidencePath -Policy $policy

    [System.IO.File]::AppendAllText($validatedPackage, "changed")
    Confirm-Throws `
        -ExpectedPattern "does not match release evidence" `
        -Action {
        $null = Confirm-StoreSubmissionEvidence -EvidencePath $evidencePath -Policy $policy
    }

    $buildScriptPath = Join-Path $PSScriptRoot "BuildStoreSubmission.ps1"
    Confirm-FileContainsLiteral -Path $buildScriptPath -ExpectedText '"/t:Rebuild"'
    Confirm-FileContainsLiteral -Path $buildScriptPath -ExpectedText '$submissionOutputConfiguration = "ReleaseStoreSubmission"'
    Confirm-FileContainsLiteral -Path $buildScriptPath -ExpectedText 'Confirm-StoreSubmissionArtifacts'
    Confirm-FileContainsLiteral -Path $buildScriptPath -ExpectedText 'Confirm-StoreSubmissionEvidence'
    Confirm-FileContainsLiteral -Path $buildScriptPath -ExpectedText 'Local\Stereo2Spatial.StoreSubmission'

    $wackScriptPath = Join-Path $PSScriptRoot "RunStoreCertificationValidation.ps1"
    Confirm-FileContainsLiteral -Path $wackScriptPath -ExpectedText '$evidence.validated_msix_path'
    Confirm-FileContainsLiteral -Path $wackScriptPath -ExpectedText 'Explicit -PackagePath requires -EvidencePath'
    Confirm-FileContainsLiteral -Path $wackScriptPath -ExpectedText '".wack-input-{0}.msix"'
    Confirm-FileContainsLiteral -Path $wackScriptPath -ExpectedText 'if ($BuildStorePackage)'
    Confirm-FileContainsLiteral -Path $wackScriptPath -ExpectedText 'must not overwrite a validated Store artifact'
    Confirm-FileExcludesLiteral -Path $wackScriptPath -ForbiddenText 'Sort-Object LastWriteTime'

    $ciGatePath = Join-Path $PSScriptRoot "RunCIGate.ps1"
    $releaseGatePath = Join-Path $PSScriptRoot "RunReleaseGate.ps1"
    foreach ($gatePath in @($ciGatePath, $releaseGatePath)) {
        Confirm-FileContainsLiteral -Path $gatePath -ExpectedText 'Package.CI.appxmanifest'
        Confirm-FileContainsLiteral -Path $gatePath -ExpectedText '/p:PackageIdentityChannel=CI'
        Confirm-FileExcludesLiteral -Path $gatePath -ForbiddenText '/p:PackageIdentityChannel=Store'
        Confirm-FileExcludesLiteral -Path $gatePath -ForbiddenText 'Package.Store.appxmanifest'
    }

    $repoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
    $ciMetadata = Get-AppPackageMetadata `
        -RepoRoot $repoRoot `
        -ManifestRelativePath "Stereo2Spatial\Stereo2Spatial\Package.CI.appxmanifest"
    Confirm-AppPackageMetadata `
        -Metadata $ciMetadata `
        -ExpectedIdentityName "Stereo2Spatial.CI" `
        -ExpectedPublisher ([string]$pinnedPolicy.Publisher) `
        -ExpectedVersion "2.0.0.0"

    $storeMetadata = Get-AppPackageMetadata `
        -RepoRoot $repoRoot `
        -ManifestRelativePath "Stereo2Spatial\Stereo2Spatial\Package.Store.appxmanifest"
    Confirm-AppPackageMetadata `
        -Metadata $storeMetadata `
        -ExpectedIdentityName ([string]$pinnedPolicy.IdentityName) `
        -ExpectedPublisher ([string]$pinnedPolicy.Publisher) `
        -ExpectedVersion "2.0.0.0"

    Write-Host "Store submission artifact validation tests passed."
}
finally {
    if (Test-Path -LiteralPath $fixtureRoot) {
        Remove-Item -LiteralPath $fixtureRoot -Recurse -Force
    }
}
