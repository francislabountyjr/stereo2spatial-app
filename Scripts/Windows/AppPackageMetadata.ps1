function Get-AppPackageMetadata {
    param(
        [Parameter(Mandatory = $true)]
        [string]$RepoRoot,

        [string]$ManifestRelativePath = "Stereo2Spatial\Stereo2Spatial\Package.appxmanifest"
    )

    $manifestPath = Join-Path $RepoRoot $ManifestRelativePath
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
        DisplayName = if ($propertiesNode) { [string]$propertiesNode.DisplayName } else { "" }
        PublisherDisplayName = if ($propertiesNode) { [string]$propertiesNode.PublisherDisplayName } else { "" }
        ExecutableName = $executableName
    }
}

function Resolve-AppBuildOutputConfigurationName {
    param(
        [Parameter(Mandatory = $true)]
        [string]$Configuration,

        [string]$PackageIdentityChannel = "Dev"
    )

    if ($Configuration -eq "Release" -and $PackageIdentityChannel -eq "Store") {
        return "ReleaseStore"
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
