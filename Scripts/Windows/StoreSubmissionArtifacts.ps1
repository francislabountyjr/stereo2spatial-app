function Get-StoreSubmissionPolicy {
    param(
        [string]$PolicyPath = (Join-Path $PSScriptRoot "StoreSubmissionPolicy.psd1")
    )

    if (-not (Test-Path -LiteralPath $PolicyPath -PathType Leaf)) {
        throw "Store submission policy not found at '$PolicyPath'."
    }

    $policy = Import-PowerShellDataFile -LiteralPath $PolicyPath
    foreach ($field in @("IdentityName", "Publisher", "PackageFamilyName", "ProcessorArchitecture")) {
        if ([string]::IsNullOrWhiteSpace([string]$policy[$field])) {
            throw "Store submission policy '$PolicyPath' is missing '$field'."
        }
    }

    return $policy
}

function Get-StorePackageIdentity {
    param(
        [Parameter(Mandatory = $true)]
        [string]$PackagePath
    )

    $resolvedPackagePath = (Resolve-Path -LiteralPath $PackagePath).Path
    Add-Type -AssemblyName System.IO.Compression.FileSystem

    $archive = [System.IO.Compression.ZipFile]::OpenRead($resolvedPackagePath)
    try {
        $manifestEntry = $archive.GetEntry("AppxManifest.xml")
        if (-not $manifestEntry) {
            throw "Package '$resolvedPackagePath' does not contain AppxManifest.xml."
        }

        $reader = [System.IO.StreamReader]::new($manifestEntry.Open())
        try {
            [xml]$manifest = $reader.ReadToEnd()
        }
        finally {
            $reader.Dispose()
        }
    }
    finally {
        $archive.Dispose()
    }

    $identity = $manifest.Package.Identity
    if (-not $identity) {
        throw "Package '$resolvedPackagePath' is missing its Identity element."
    }

    return [pscustomobject]@{
        PackagePath = $resolvedPackagePath
        IdentityName = [string]$identity.Name
        Publisher = [string]$identity.Publisher
        Version = [string]$identity.Version
        ProcessorArchitecture = [string]$identity.ProcessorArchitecture
    }
}

function Confirm-StorePackageIdentity {
    param(
        [Parameter(Mandatory = $true)]
        [psobject]$Identity,

        [Parameter(Mandatory = $true)]
        [System.Collections.IDictionary]$Policy,

        [Parameter(Mandatory = $true)]
        [string]$ExpectedVersion,

        [Parameter(Mandatory = $true)]
        [string]$ArtifactLabel
    )

    $expectations = @(
        [pscustomobject]@{ Label = "identity name"; Expected = [string]$Policy.IdentityName; Actual = [string]$Identity.IdentityName }
        [pscustomobject]@{ Label = "publisher"; Expected = [string]$Policy.Publisher; Actual = [string]$Identity.Publisher }
        [pscustomobject]@{ Label = "version"; Expected = $ExpectedVersion; Actual = [string]$Identity.Version }
        [pscustomobject]@{ Label = "processor architecture"; Expected = [string]$Policy.ProcessorArchitecture; Actual = [string]$Identity.ProcessorArchitecture }
    )

    foreach ($expectation in $expectations) {
        if ($expectation.Expected -cne $expectation.Actual) {
            throw "$ArtifactLabel has invalid $($expectation.Label) '$($expectation.Actual)'; expected '$($expectation.Expected)'."
        }
    }
}

function Get-StoreZipEntrySha256 {
    param(
        [Parameter(Mandatory = $true)]
        [System.IO.Compression.ZipArchiveEntry]$Entry
    )

    $algorithm = [System.Security.Cryptography.SHA256]::Create()
    $stream = $Entry.Open()
    try {
        $hashBytes = $algorithm.ComputeHash($stream)
        return [System.BitConverter]::ToString($hashBytes).Replace("-", "")
    }
    finally {
        $stream.Dispose()
        $algorithm.Dispose()
    }
}

function Export-StoreUploadPackage {
    param(
        [Parameter(Mandatory = $true)]
        [string]$UploadPackagePath,

        [Parameter(Mandatory = $true)]
        [string]$DestinationPackagePath
    )

    $resolvedUploadPath = (Resolve-Path -LiteralPath $UploadPackagePath).Path
    $destinationPath = [System.IO.Path]::GetFullPath($DestinationPackagePath)
    $destinationDirectory = Split-Path -Path $destinationPath -Parent
    if (-not (Test-Path -LiteralPath $destinationDirectory)) {
        New-Item -ItemType Directory -Path $destinationDirectory -Force | Out-Null
    }

    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $archive = [System.IO.Compression.ZipFile]::OpenRead($resolvedUploadPath)
    try {
        $packageEntries = @($archive.Entries | Where-Object {
                [System.IO.Path]::GetExtension($_.FullName) -in @(
                    ".msix",
                    ".appx",
                    ".msixbundle",
                    ".appxbundle")
            })
        if ($packageEntries.Count -ne 1 -or
            [System.IO.Path]::GetExtension($packageEntries[0].FullName) -ne ".msix") {
            $entryNames = @($packageEntries | ForEach-Object { $_.FullName }) -join ", "
            throw "Store upload '$resolvedUploadPath' must contain exactly one nested .msix and no other package payloads; found $($packageEntries.Count): $entryNames."
        }

        $symbolEntries = @($archive.Entries | Where-Object {
                [System.IO.Path]::GetExtension($_.FullName) -eq ".appxsym"
            })
        if ($symbolEntries.Count -ne 1) {
            throw "Store upload '$resolvedUploadPath' must contain exactly one nested .appxsym symbol package; found $($symbolEntries.Count)."
        }

        if (Test-Path -LiteralPath $destinationPath) {
            Remove-Item -LiteralPath $destinationPath -Force
        }

        $sourceStream = $packageEntries[0].Open()
        try {
            $destinationStream = [System.IO.File]::Open(
                $destinationPath,
                [System.IO.FileMode]::CreateNew,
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

        return [pscustomobject]@{
            UploadPackagePath = $resolvedUploadPath
            NestedEntryName = $packageEntries[0].FullName
            NestedSymbolEntryName = $symbolEntries[0].FullName
            NestedSymbolPackageSha256 = Get-StoreZipEntrySha256 -Entry $symbolEntries[0]
            ExportedPackagePath = $destinationPath
        }
    }
    finally {
        $archive.Dispose()
    }
}

function Get-StoreArtifactSha256 {
    param(
        [Parameter(Mandatory = $true)]
        [string]$Path
    )

    return (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash
}

function Confirm-StoreSubmissionArtifacts {
    param(
        [Parameter(Mandatory = $true)]
        [string]$UploadPackagePath,

        [Parameter(Mandatory = $true)]
        [string]$ValidatedPackagePath,

        [string]$SidecarPackagePath = "",

        [string]$SymbolPackagePath = "",

        [Parameter(Mandatory = $true)]
        [System.Collections.IDictionary]$Policy,

        [Parameter(Mandatory = $true)]
        [string]$ExpectedVersion
    )

    $export = Export-StoreUploadPackage `
        -UploadPackagePath $UploadPackagePath `
        -DestinationPackagePath $ValidatedPackagePath
    try {
        $nestedIdentity = Get-StorePackageIdentity -PackagePath $export.ExportedPackagePath
        Confirm-StorePackageIdentity `
            -Identity $nestedIdentity `
            -Policy $Policy `
            -ExpectedVersion $ExpectedVersion `
            -ArtifactLabel "Nested Store upload package"

        $sidecarIdentity = $null
        if (-not [string]::IsNullOrWhiteSpace($SidecarPackagePath)) {
            $sidecarIdentity = Get-StorePackageIdentity -PackagePath $SidecarPackagePath
            Confirm-StorePackageIdentity `
                -Identity $sidecarIdentity `
                -Policy $Policy `
                -ExpectedVersion $ExpectedVersion `
                -ArtifactLabel "Standalone Store package"
        }

        $symbolPackagePathResolved = if ([string]::IsNullOrWhiteSpace($SymbolPackagePath)) {
            ""
        }
        else {
            (Resolve-Path -LiteralPath $SymbolPackagePath).Path
        }
        $symbolPackageSha256 = if ($symbolPackagePathResolved) {
            Get-StoreArtifactSha256 -Path $symbolPackagePathResolved
        }
        else {
            ""
        }
        if ($symbolPackageSha256 -and
            $symbolPackageSha256 -cne $export.NestedSymbolPackageSha256) {
            throw "Nested Store upload symbol package SHA-256 '$($export.NestedSymbolPackageSha256)' does not match standalone symbol package '$symbolPackageSha256'."
        }

        return [pscustomobject]@{
            IdentityName = $nestedIdentity.IdentityName
            Publisher = $nestedIdentity.Publisher
            Version = $nestedIdentity.Version
            ProcessorArchitecture = $nestedIdentity.ProcessorArchitecture
            PackageFamilyName = [string]$Policy.PackageFamilyName
            NestedEntryName = $export.NestedEntryName
            NestedSymbolEntryName = $export.NestedSymbolEntryName
            NestedSymbolPackageSha256 = $export.NestedSymbolPackageSha256
            UploadPackagePath = (Resolve-Path -LiteralPath $UploadPackagePath).Path
            UploadPackageSha256 = Get-StoreArtifactSha256 -Path $UploadPackagePath
            ValidatedPackagePath = $nestedIdentity.PackagePath
            ValidatedPackageSha256 = Get-StoreArtifactSha256 -Path $nestedIdentity.PackagePath
            SidecarPackagePath = if ($sidecarIdentity) { $sidecarIdentity.PackagePath } else { "" }
            SidecarPackageSha256 = if ($sidecarIdentity) { Get-StoreArtifactSha256 -Path $sidecarIdentity.PackagePath } else { "" }
            SymbolPackagePath = $symbolPackagePathResolved
            SymbolPackageSha256 = $symbolPackageSha256
        }
    }
    catch {
        if (Test-Path -LiteralPath $export.ExportedPackagePath) {
            Remove-Item -LiteralPath $export.ExportedPackagePath -Force
        }
        throw
    }
}

function Confirm-StoreSubmissionEvidence {
    param(
        [Parameter(Mandatory = $true)]
        [string]$EvidencePath,

        [Parameter(Mandatory = $true)]
        [System.Collections.IDictionary]$Policy
    )

    $resolvedEvidencePath = (Resolve-Path -LiteralPath $EvidencePath).Path
    $evidence = Get-Content -LiteralPath $resolvedEvidencePath -Raw | ConvertFrom-Json
    foreach ($field in @(
            "version",
            "package_identity",
            "publisher",
            "processor_architecture",
            "package_family_name",
            "nested_entry_name",
            "nested_symbol_entry_name",
            "nested_symbol_sha256",
            "msixupload_path",
            "msixupload_sha256",
            "validated_msix_path",
            "validated_msix_sha256",
            "symbol_package_path",
            "symbol_package_sha256")) {
        if ([string]::IsNullOrWhiteSpace([string]$evidence.$field)) {
            throw "Release evidence '$resolvedEvidencePath' is missing '$field'."
        }
    }

    $evidenceIdentity = [pscustomobject]@{
        IdentityName = [string]$evidence.package_identity
        Publisher = [string]$evidence.publisher
        Version = [string]$evidence.version
        ProcessorArchitecture = [string]$evidence.processor_architecture
    }
    Confirm-StorePackageIdentity `
        -Identity $evidenceIdentity `
        -Policy $Policy `
        -ExpectedVersion ([string]$evidence.version) `
        -ArtifactLabel "Release evidence"
    if ([string]$evidence.package_family_name -cne [string]$Policy.PackageFamilyName) {
        throw "Release evidence has invalid package family name '$($evidence.package_family_name)'; expected '$($Policy.PackageFamilyName)'."
    }

    $hashChecks = @(
        [pscustomobject]@{ Label = "Store upload"; Path = [string]$evidence.msixupload_path; ExpectedHash = [string]$evidence.msixupload_sha256 }
        [pscustomobject]@{ Label = "validated nested package"; Path = [string]$evidence.validated_msix_path; ExpectedHash = [string]$evidence.validated_msix_sha256 }
        [pscustomobject]@{ Label = "symbol package"; Path = [string]$evidence.symbol_package_path; ExpectedHash = [string]$evidence.symbol_package_sha256 }
    )
    if (-not [string]::IsNullOrWhiteSpace([string]$evidence.msix_path)) {
        $hashChecks += [pscustomobject]@{
            Label = "standalone package"
            Path = [string]$evidence.msix_path
            ExpectedHash = [string]$evidence.msix_sha256
        }
    }

    foreach ($hashCheck in $hashChecks) {
        if (-not (Test-Path -LiteralPath $hashCheck.Path -PathType Leaf)) {
            throw "$($hashCheck.Label) referenced by '$resolvedEvidencePath' does not exist at '$($hashCheck.Path)'."
        }

        $actualHash = Get-StoreArtifactSha256 -Path $hashCheck.Path
        if ($actualHash -cne $hashCheck.ExpectedHash) {
            throw "$($hashCheck.Label) SHA-256 '$actualHash' does not match release evidence '$($hashCheck.ExpectedHash)'."
        }
    }

    $scratchPath = Join-Path `
    (Split-Path -Path $resolvedEvidencePath -Parent) `
    (".evidence-validation-{0}.msix" -f [Guid]::NewGuid().ToString("N"))
    try {
        $export = Export-StoreUploadPackage `
            -UploadPackagePath ([string]$evidence.msixupload_path) `
            -DestinationPackagePath $scratchPath
        $nestedIdentity = Get-StorePackageIdentity -PackagePath $export.ExportedPackagePath
        Confirm-StorePackageIdentity `
            -Identity $nestedIdentity `
            -Policy $Policy `
            -ExpectedVersion ([string]$evidence.version) `
            -ArtifactLabel "Nested Store upload package"
        if ([string]$export.NestedEntryName -cne [string]$evidence.nested_entry_name) {
            throw "Nested Store package entry '$($export.NestedEntryName)' does not match release evidence '$($evidence.nested_entry_name)'."
        }
        if ([string]$export.NestedSymbolEntryName -cne [string]$evidence.nested_symbol_entry_name) {
            throw "Nested Store symbol entry '$($export.NestedSymbolEntryName)' does not match release evidence '$($evidence.nested_symbol_entry_name)'."
        }
        if ([string]$export.NestedSymbolPackageSha256 -cne [string]$evidence.nested_symbol_sha256) {
            throw "Nested Store symbol package SHA-256 '$($export.NestedSymbolPackageSha256)' does not match release evidence '$($evidence.nested_symbol_sha256)'."
        }
        if ([string]$export.NestedSymbolPackageSha256 -cne [string]$evidence.symbol_package_sha256) {
            throw "Nested Store symbol package SHA-256 '$($export.NestedSymbolPackageSha256)' does not match the standalone symbol package '$($evidence.symbol_package_sha256)'."
        }
        $nestedHash = Get-StoreArtifactSha256 -Path $export.ExportedPackagePath
        if ($nestedHash -cne [string]$evidence.validated_msix_sha256) {
            throw "Nested Store upload package SHA-256 '$nestedHash' does not match the WACK package '$($evidence.validated_msix_sha256)'."
        }
    }
    finally {
        if (Test-Path -LiteralPath $scratchPath) {
            Remove-Item -LiteralPath $scratchPath -Force
        }
    }

    return $evidence
}
