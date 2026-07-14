function Get-AppPackageMetadata {
    param(
        [Parameter(Mandatory = $true)]
        [string]$RepoRoot,

        [string]$ManifestRelativePath = "Stereo2Spatial\Stereo2Spatial\Package.appxmanifest"
    )

    $manifestPath = if ([System.IO.Path]::IsPathRooted($ManifestRelativePath)) {
        [System.IO.Path]::GetFullPath($ManifestRelativePath)
    }
    else {
        Join-Path $RepoRoot $ManifestRelativePath
    }
    if (-not (Test-Path -LiteralPath $manifestPath)) {
        throw "Package manifest not found at '$manifestPath'."
    }

    [xml]$manifestXml = Get-Content -LiteralPath $manifestPath -Raw
    $namespaceManager = New-Object System.Xml.XmlNamespaceManager($manifestXml.NameTable)
    $namespaceManager.AddNamespace("appx", "http://schemas.microsoft.com/appx/manifest/foundation/windows10")

    $identityNode = $manifestXml.SelectSingleNode("/appx:Package/appx:Identity", $namespaceManager)
    if ($null -eq $identityNode) {
        throw "Package manifest is missing the Identity node."
    }

    $propertiesNode = $manifestXml.SelectSingleNode("/appx:Package/appx:Properties", $namespaceManager)
    $applicationNode = $manifestXml.SelectSingleNode("/appx:Package/appx:Applications/appx:Application", $namespaceManager)

    $projectPath = Join-Path $RepoRoot "Stereo2Spatial\Stereo2Spatial\Stereo2Spatial.vcxproj"
    $defaultExecutableName = [System.IO.Path]::GetFileNameWithoutExtension($projectPath) + ".exe"
    $executableName = $defaultExecutableName
    if ($applicationNode -and -not [string]::IsNullOrWhiteSpace($applicationNode.Executable)) {
        $manifestExecutable = [string]$applicationNode.Executable
        if ($manifestExecutable -and $manifestExecutable -notlike '$targetnametoken$*') {
            $executableName = [System.IO.Path]::GetFileName($manifestExecutable)
        }
    }

    [pscustomobject]@{
        ManifestPath = $manifestPath
        IdentityName = [string]$identityNode.Name
        Publisher = [string]$identityNode.Publisher
        Version = [string]$identityNode.Version
        ProcessorArchitecture = [string]$identityNode.ProcessorArchitecture
        DisplayName = if ($propertiesNode) { [string]$propertiesNode.DisplayName } else { "" }
        PublisherDisplayName = if ($propertiesNode) { [string]$propertiesNode.PublisherDisplayName } else { "" }
        ExecutableName = $executableName
    }
}

function Confirm-AppPackageMetadata {
    param(
        [Parameter(Mandatory = $true)]
        [psobject]$Metadata,

        [Parameter(Mandatory = $true)]
        [string]$ExpectedIdentityName,

        [Parameter(Mandatory = $true)]
        [string]$ExpectedPublisher,

        [Parameter(Mandatory = $true)]
        [string]$ExpectedVersion,

        [string]$ExpectedProcessorArchitecture = ""
    )

    $expectations = @(
        [pscustomobject]@{ Label = "identity name"; Expected = $ExpectedIdentityName; Actual = [string]$Metadata.IdentityName }
        [pscustomobject]@{ Label = "publisher"; Expected = $ExpectedPublisher; Actual = [string]$Metadata.Publisher }
        [pscustomobject]@{ Label = "version"; Expected = $ExpectedVersion; Actual = [string]$Metadata.Version }
    )
    if (-not [string]::IsNullOrWhiteSpace($ExpectedProcessorArchitecture)) {
        $expectations += [pscustomobject]@{
            Label = "processor architecture"
            Expected = $ExpectedProcessorArchitecture
            Actual = [string]$Metadata.ProcessorArchitecture
        }
    }

    foreach ($expectation in $expectations) {
        if ($expectation.Expected -cne $expectation.Actual) {
            throw "Generated package manifest has invalid $($expectation.Label) '$($expectation.Actual)'; expected '$($expectation.Expected)'."
        }
    }
}

function Resolve-AppBuildOutputConfigurationName {
    param(
        [Parameter(Mandatory = $true)]
        [string]$Configuration,

        [string]$PackageIdentityChannel = "Dev"
    )

    if ($Configuration -eq "Release" -and $PackageIdentityChannel -in @("CI", "Store")) {
        return "Release$PackageIdentityChannel"
    }

    return $Configuration
}

function Get-AppBuildLayout {
    param(
        [Parameter(Mandatory = $true)]
        [string]$RepoRoot,

        [string]$Platform = "x64",

        [string]$Configuration = "Release",

        [string]$PackageIdentityChannel = "Dev"
    )

    $outputConfiguration = Resolve-AppBuildOutputConfigurationName `
        -Configuration $Configuration `
        -PackageIdentityChannel $PackageIdentityChannel
    $buildRoot = Join-Path $RepoRoot "Stereo2Spatial\$Platform\$outputConfiguration"

    [pscustomobject]@{
        OutputConfiguration = $outputConfiguration
        BuildRoot = $buildRoot
        ManifestPath = Join-Path $buildRoot "AppxManifest.xml"
    }
}
