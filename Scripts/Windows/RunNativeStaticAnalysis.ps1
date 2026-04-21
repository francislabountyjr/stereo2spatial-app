param(
    [string]$MsBuildPath = "",
    [string[]]$AnalysisProjects = @(),
    [switch]$FailOnAnalysisFindings,
    [switch]$SkipStaticAnalysis
)

$ErrorActionPreference = "Stop"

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

function Invoke-Step {
    param(
        [string]$Title,
        [scriptblock]$Action
    )

    Write-Host ""
    Write-Host "==> $Title"
    & $Action
}

function Convert-ToRelativeRepoPath {
    param(
        [Parameter(Mandatory = $true)]
        [string]$RepoRoot,

        [Parameter(Mandatory = $true)]
        [string]$Path
    )

    $normalizedRepoRoot = [System.IO.Path]::GetFullPath($RepoRoot).TrimEnd('\')
    $normalizedPath = [System.IO.Path]::GetFullPath($Path)
    if ($normalizedPath.StartsWith($normalizedRepoRoot, [System.StringComparison]::OrdinalIgnoreCase)) {
        return $normalizedPath.Substring($normalizedRepoRoot.Length).TrimStart('\')
    }

    return $normalizedPath
}

function Get-ProjectDisableSpecificWarnings {
    param(
        [Parameter(Mandatory = $true)]
        [string]$ProjectPath
    )

    if (-not (Test-Path -LiteralPath $ProjectPath)) {
        throw "Project '$ProjectPath' was not found."
    }

    [xml]$projectXml = Get-Content -LiteralPath $ProjectPath -Raw
    $namespaceManager = New-Object System.Xml.XmlNamespaceManager($projectXml.NameTable)
    $namespaceManager.AddNamespace("msb", "http://schemas.microsoft.com/developer/msbuild/2003")

    $warningSuppressions = [System.Collections.Generic.List[object]]::new()
    foreach ($node in @($projectXml.SelectNodes("//msb:DisableSpecificWarnings", $namespaceManager))) {
        $relativeSourcePath = $null
        for ($ancestor = $node.ParentNode; $null -ne $ancestor; $ancestor = $ancestor.ParentNode) {
            if ($ancestor.LocalName -ne "ClCompile") {
                continue
            }

            $includeAttribute = $ancestor.Attributes["Include"]
            if ($includeAttribute) {
                $relativeSourcePath = ([string]$includeAttribute.Value).Replace('\', '/')
            }

            break
        }

        foreach ($match in [System.Text.RegularExpressions.Regex]::Matches([string]$node.InnerText, '(?<!\d)\d{4}(?!\d)')) {
            $warningSuppressions.Add(
                [pscustomobject]@{
                    Id = $match.Value
                    Path = $relativeSourcePath
                })
        }
    }

    return @(
        $warningSuppressions |
            Sort-Object @{ Expression = { if ([string]::IsNullOrWhiteSpace($_.Path)) { '' } else { $_.Path } } }, Id -Unique
    )
}

function Normalize-WarningSuppressionPath {
    param([AllowNull()][string]$Path)

    if ([string]::IsNullOrWhiteSpace($Path)) {
        return $null
    }

    return ([string]$Path).Replace('\', '/')
}

function Format-WarningSuppressionKey {
    param([Parameter(Mandatory = $true)]$Suppression)

    $normalizedPath = Normalize-WarningSuppressionPath -Path $Suppression.Path
    if ($normalizedPath) {
        return "$([string]$Suppression.Id)@$normalizedPath"
    }

    return "$([string]$Suppression.Id)@<project>"
}

function Assert-WarningSuppressionBaseline {
    param(
        [Parameter(Mandatory = $true)]
        [string]$RepoRoot,

        [Parameter(Mandatory = $true)]
        [hashtable]$BaselineWarningSuppressions
    )

    foreach ($projectEntry in $BaselineWarningSuppressions.GetEnumerator()) {
        $relativeProjectPath = [string]$projectEntry.Key
        $projectPath = Join-Path $RepoRoot $relativeProjectPath.Replace('/', '\')
        $expectedSuppressions = @($projectEntry.Value)
        if ($expectedSuppressions.Count -eq 0) {
            throw "Warning suppression baseline for '$relativeProjectPath' must not be empty."
        }

        foreach ($suppression in $expectedSuppressions) {
            if ([string]::IsNullOrWhiteSpace([string]$suppression.Id)) {
                throw "Warning suppression baseline for '$relativeProjectPath' contains an entry without an Id."
            }

            if ([string]::IsNullOrWhiteSpace([string]$suppression.Justification)) {
                throw "Warning suppression baseline for '$relativeProjectPath' is missing a justification for warning $($suppression.Id)."
            }
        }

        $expectedWarningSuppressions = @(
            $expectedSuppressions |
                ForEach-Object {
                    [pscustomobject]@{
                        Id = [string]$_.Id
                        Path = Normalize-WarningSuppressionPath -Path ([string]$_.Path)
                    }
                } |
                Sort-Object @{ Expression = { if ([string]::IsNullOrWhiteSpace($_.Path)) { '' } else { $_.Path } } }, Id -Unique
        )
        $actualWarningSuppressions = @(Get-ProjectDisableSpecificWarnings -ProjectPath $projectPath)

        $expectedWarningKeys = @($expectedWarningSuppressions | ForEach-Object { Format-WarningSuppressionKey -Suppression $_ })
        $actualWarningKeys = @($actualWarningSuppressions | ForEach-Object { Format-WarningSuppressionKey -Suppression $_ })

        $missingWarnings = @($expectedWarningKeys | Where-Object { $_ -notin $actualWarningKeys })
        $unexpectedWarnings = @($actualWarningKeys | Where-Object { $_ -notin $expectedWarningKeys })
        if ($missingWarnings.Count -gt 0 -or $unexpectedWarnings.Count -gt 0) {
            $missingText = if ($missingWarnings.Count -gt 0) { " missing=$($missingWarnings -join ',')" } else { "" }
            $unexpectedText = if ($unexpectedWarnings.Count -gt 0) { " unexpected=$($unexpectedWarnings -join ',')" } else { "" }
            throw "Warning suppression baseline drift detected for '$relativeProjectPath'.$missingText$unexpectedText"
        }

        Write-Host "Verified warning suppression baseline for ${relativeProjectPath}: $($actualWarningKeys -join ', ')"
    }
}

function Invoke-MSBuildStaticAnalysis {
    param(
        [Parameter(Mandatory = $true)]
        [string]$RepoRoot,

        [Parameter(Mandatory = $true)]
        [string]$MsBuildPath,

        [Parameter(Mandatory = $true)]
        [hashtable]$BuildSpec
    )

    $projectPath = Join-Path $RepoRoot ([string]$BuildSpec.ProjectPath).Replace('/', '\')
    if (-not (Test-Path -LiteralPath $projectPath)) {
        throw "Static analysis project '$projectPath' was not found."
    }

    $artifactRoot = Join-Path $RepoRoot ".artifacts\native_static_analysis"
    New-Item -ItemType Directory -Path $artifactRoot -Force | Out-Null
    $analysisTempRoot = Join-Path $artifactRoot "tmp"
    New-Item -ItemType Directory -Path $analysisTempRoot -Force | Out-Null

    $logFileName = ([string]$BuildSpec.ProjectPath).Replace('/', '_').Replace('\', '_').Replace('.vcxproj', '') + ".analysis.log"
    $logPath = Join-Path $artifactRoot $logFileName
    Remove-Item -LiteralPath $logPath -Force -ErrorAction SilentlyContinue

    $msbuildArguments = @(
        $projectPath,
        "/t:Rebuild",
        "/p:Configuration=$([string]$BuildSpec.Configuration)",
        "/p:Platform=$([string]$BuildSpec.Platform)",
        "/p:RunCppAnalysis=true",
        "/p:EnableMicrosoftCodeAnalysis=true",
        "/p:EnableCppCoreCheck=true",
        "/p:CodeAnalysisTreatWarningsAsErrors=false",
        "/p:UseMultiToolTask=false",
        "/p:CL_MPCount=1",
        "/m:1",
        "/fl",
        "/flp:Verbosity=minimal;Encoding=UTF-8;LogFile=$logPath",
        "/v:minimal"
    )

    if (-not [string]::IsNullOrWhiteSpace([string]$BuildSpec.PackageIdentityChannel)) {
        $msbuildArguments += "/p:PackageIdentityChannel=$([string]$BuildSpec.PackageIdentityChannel)"
    }

    if ($null -ne $BuildSpec.BuildProjectReferences) {
        $buildProjectReferencesValue = if ([bool]$BuildSpec.BuildProjectReferences) { "true" } else { "false" }
        $msbuildArguments += "/p:BuildProjectReferences=$buildProjectReferencesValue"
    }

    $previousTemp = $env:TEMP
    $previousTmp = $env:TMP
    try {
        $env:TEMP = $analysisTempRoot
        $env:TMP = $analysisTempRoot

        & $MsBuildPath @msbuildArguments
        if ($LASTEXITCODE -ne 0) {
            throw "$([string]$BuildSpec.Description) failed."
        }
    }
    finally {
        $env:TEMP = $previousTemp
        $env:TMP = $previousTmp
    }

    $firstPartyFindings = [System.Collections.Generic.List[string]]::new()
    if (Test-Path -LiteralPath $logPath) {
        foreach ($line in Get-Content -LiteralPath $logPath) {
            if ($line -notmatch '^(?<path>[A-Za-z]:\\[^:(]+)\((?<line>\d+)(?:,\d+)?\):\s+(warning|error)\s+(?<rule>C\d+):') {
                continue
            }

            $findingPath = $matches['path']
            $fullFindingPath = [System.IO.Path]::GetFullPath($findingPath)
            if (-not $fullFindingPath.StartsWith([System.IO.Path]::GetFullPath($RepoRoot), [System.StringComparison]::OrdinalIgnoreCase)) {
                continue
            }

            $normalizedRelativePath = Convert-ToRelativeRepoPath -RepoRoot $RepoRoot -Path $fullFindingPath
            $normalizedRelativePath = $normalizedRelativePath.Replace('\', '/')
            if ($normalizedRelativePath.StartsWith('.deps/', [System.StringComparison]::OrdinalIgnoreCase) -or
                $normalizedRelativePath.StartsWith('Stereo2Spatial/packages/', [System.StringComparison]::OrdinalIgnoreCase) -or
                $normalizedRelativePath.StartsWith('Stereo2Spatial/Stereo2Spatial/Backend/ThirdParty/', [System.StringComparison]::OrdinalIgnoreCase) -or
                $normalizedRelativePath.StartsWith('ThirdParty/', [System.StringComparison]::OrdinalIgnoreCase)) {
                continue
            }

            $firstPartyFindings.Add("$normalizedRelativePath($($matches['line'])):$($matches['rule'])")
        }
    }

    return [pscustomobject]@{
        LogPath = $logPath
        FirstPartyFindings = @($firstPartyFindings | Select-Object -Unique)
    }
}

$repoRoot = Resolve-RepoRoot
$msbuild = Resolve-MSBuildPath -PreferredPath $MsBuildPath
$baselinePath = Join-Path $PSScriptRoot "NativeStaticAnalysisBaseline.psd1"
if (-not (Test-Path -LiteralPath $baselinePath)) {
    throw "C++ static-analysis baseline not found at '$baselinePath'."
}

$baseline = Import-PowerShellDataFile -Path $baselinePath
if (-not $baseline.WarningSuppressions) {
    throw "C++ static-analysis baseline is missing WarningSuppressions."
}

if (-not $SkipStaticAnalysis -and -not $baseline.AnalysisBuilds) {
    throw "C++ static-analysis baseline is missing AnalysisBuilds."
}

if ($AnalysisProjects.Count -gt 0 -and $SkipStaticAnalysis) {
    throw "AnalysisProjects cannot be combined with -SkipStaticAnalysis."
}

Write-Host "Stereo2Spatial C++ static analysis"
Write-Host "Repo root: $repoRoot"
Write-Host "MSBuild: $msbuild"

Invoke-Step -Title "Verify warning suppression baseline" -Action {
    Assert-WarningSuppressionBaseline `
        -RepoRoot $repoRoot `
        -BaselineWarningSuppressions $baseline.WarningSuppressions
}

if (-not $SkipStaticAnalysis) {
    $selectedAnalysisBuilds = @($baseline.AnalysisBuilds)
    if ($AnalysisProjects.Count -gt 0) {
        $requestedProjects = @(
            $AnalysisProjects |
                ForEach-Object { ([string]$_).Replace('\', '/') } |
                Where-Object { -not [string]::IsNullOrWhiteSpace($_) } |
                Select-Object -Unique
        )
        $selectedAnalysisBuilds = @(
            $selectedAnalysisBuilds |
                Where-Object { ([string]$_.ProjectPath).Replace('\', '/') -in $requestedProjects }
        )

        $selectedProjectPaths = @(
            $selectedAnalysisBuilds |
                ForEach-Object { ([string]$_.ProjectPath).Replace('\', '/') } |
                Select-Object -Unique
        )
        $missingProjects = @($requestedProjects | Where-Object { $_ -notin $selectedProjectPaths })
        if ($missingProjects.Count -gt 0) {
            throw "AnalysisProjects did not match any configured analysis build: $($missingProjects -join ', ')"
        }
    }

    foreach ($buildSpec in $selectedAnalysisBuilds) {
        Invoke-Step -Title ([string]$buildSpec.Description) -Action {
            $analysisResult = Invoke-MSBuildStaticAnalysis `
                -RepoRoot $repoRoot `
                -MsBuildPath $msbuild `
                -BuildSpec $buildSpec
            if ($analysisResult.FirstPartyFindings.Count -gt 0) {
                Write-Warning "$([string]$buildSpec.Description) surfaced $($analysisResult.FirstPartyFindings.Count) first-party analysis finding(s). Log: $($analysisResult.LogPath)"
                $analysisResult.FirstPartyFindings | ForEach-Object { Write-Host " - $_" }
                if ($FailOnAnalysisFindings) {
                    throw "$([string]$buildSpec.Description) surfaced first-party analysis findings."
                }
            }
            else {
                Write-Host "$([string]$buildSpec.Description) completed with no first-party analysis findings. Log: $($analysisResult.LogPath)"
            }
        }
    }
}

Write-Host ""
Write-Host "C++ static analysis passed."
