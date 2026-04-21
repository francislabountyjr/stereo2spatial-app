param(
    [string]$RepoRoot = "",
    [string]$ClangFormatPath = "",
    [switch]$Fix
)

$ErrorActionPreference = "Stop"

function Resolve-RepoRoot {
    param([string]$PreferredPath)

    if (-not [string]::IsNullOrWhiteSpace($PreferredPath)) {
        return (Resolve-Path -LiteralPath $PreferredPath).Path
    }

    if (-not $PSScriptRoot) {
        throw "PSScriptRoot is not available."
    }

    return (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
}

function Resolve-ClangFormatPath {
    param([string]$PreferredPath)

    if ($PreferredPath -and (Test-Path -LiteralPath $PreferredPath)) {
        return (Resolve-Path -LiteralPath $PreferredPath).Path
    }

    $command = Get-Command clang-format.exe -ErrorAction SilentlyContinue
    if ($command) {
        return $command.Source
    }

    $candidatePaths = @(
        "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\Llvm\x64\bin\clang-format.exe",
        "C:\Program Files\Microsoft Visual Studio\18\Professional\VC\Tools\Llvm\x64\bin\clang-format.exe",
        "C:\Program Files\Microsoft Visual Studio\18\Enterprise\VC\Tools\Llvm\x64\bin\clang-format.exe",
        "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\Llvm\bin\clang-format.exe",
        "C:\Program Files\Microsoft Visual Studio\18\Professional\VC\Tools\Llvm\bin\clang-format.exe",
        "C:\Program Files\Microsoft Visual Studio\18\Enterprise\VC\Tools\Llvm\bin\clang-format.exe",
        "C:\Program Files\Microsoft Visual Studio\17\Community\VC\Tools\Llvm\x64\bin\clang-format.exe",
        "C:\Program Files\Microsoft Visual Studio\17\Professional\VC\Tools\Llvm\x64\bin\clang-format.exe",
        "C:\Program Files\Microsoft Visual Studio\17\Enterprise\VC\Tools\Llvm\x64\bin\clang-format.exe",
        "C:\Program Files\Microsoft Visual Studio\17\Community\VC\Tools\Llvm\bin\clang-format.exe",
        "C:\Program Files\Microsoft Visual Studio\17\Professional\VC\Tools\Llvm\bin\clang-format.exe",
        "C:\Program Files\Microsoft Visual Studio\17\Enterprise\VC\Tools\Llvm\bin\clang-format.exe"
    )

    foreach ($candidatePath in $candidatePaths) {
        if (Test-Path -LiteralPath $candidatePath) {
            return $candidatePath
        }
    }

    throw "clang-format.exe not found. Install LLVM tooling with Visual Studio or pass -ClangFormatPath explicitly."
}

function Get-CppSourceFilesFromDirectory {
    param(
        [string]$Path,
        [string[]]$IncludeExtensions,
        [System.Collections.Generic.HashSet[string]]$ExcludedDirectoryNames
    )

    $files = [System.Collections.Generic.List[string]]::new()
    $pendingDirectories = [System.Collections.Generic.Stack[string]]::new()
    $pendingDirectories.Push($Path)

    while ($pendingDirectories.Count -gt 0) {
        $currentDirectory = $pendingDirectories.Pop()

        foreach ($childDirectory in Get-ChildItem -LiteralPath $currentDirectory -Directory -Force -ErrorAction SilentlyContinue) {
            if ($ExcludedDirectoryNames.Contains($childDirectory.Name)) {
                continue
            }

            $pendingDirectories.Push($childDirectory.FullName)
        }

        foreach ($file in Get-ChildItem -LiteralPath $currentDirectory -File -Force -ErrorAction SilentlyContinue) {
            if ($IncludeExtensions -contains $file.Extension.ToLowerInvariant()) {
                $files.Add($file.FullName)
            }
        }
    }

    return $files
}

function Get-CppSourceFiles {
    param([string]$Root)

    $cppRoots = @(
        (Join-Path $Root "Stereo2Spatial\Stereo2Spatial"),
        (Join-Path $Root "Stereo2Spatial\Stereo2Spatial.Tests"),
        (Join-Path $Root "Stereo2Spatial\Stereo2Spatial.TestSupport"),
        (Join-Path $Root "Stereo2Spatial\Stereo2Spatial.PackagedUITests")
    )

    $includeExtensions = @(".c", ".cc", ".cpp", ".cxx", ".h", ".hpp")
    $excludedDirectoryNames = [System.Collections.Generic.HashSet[string]]::new([System.StringComparer]::OrdinalIgnoreCase)
    foreach ($excludedDirectoryName in @("ThirdParty", "Generated Files", "packages", "obj", "x64", "ARM64", "bin")) {
        $null = $excludedDirectoryNames.Add($excludedDirectoryName)
    }

    $files = foreach ($cppRoot in $cppRoots) {
        if (-not (Test-Path -LiteralPath $cppRoot -PathType Container)) {
            continue
        }

        Get-CppSourceFilesFromDirectory `
            -Path $cppRoot `
            -IncludeExtensions $includeExtensions `
            -ExcludedDirectoryNames $excludedDirectoryNames
    }

    return $files | Sort-Object -Unique
}

function Get-FileBatches {
    param(
        [string[]]$Files,
        [int]$BatchSize = 100
    )

    for ($index = 0; $index -lt $Files.Count; $index += $BatchSize) {
        $remaining = $Files.Count - $index
        $length = [Math]::Min($BatchSize, $remaining)
        , $Files[$index..($index + $length - 1)]
    }
}

$resolvedRepoRoot = Resolve-RepoRoot -PreferredPath $RepoRoot
$clangFormat = Resolve-ClangFormatPath -PreferredPath $ClangFormatPath
$cppFiles = @(Get-CppSourceFiles -Root $resolvedRepoRoot)

if ($cppFiles.Count -eq 0) {
    throw "No C++ source files were discovered under '$resolvedRepoRoot'."
}

Write-Host "Repo root: $resolvedRepoRoot"
Write-Host "clang-format: $clangFormat"
Write-Host "C++ files: $($cppFiles.Count)"

if ($Fix) {
    foreach ($cppFileBatch in Get-FileBatches -Files $cppFiles) {
        & $clangFormat -i -style=file @cppFileBatch
        if ($LASTEXITCODE -ne 0) {
            throw "clang-format failed while applying the C++ formatting contract."
        }
    }

    Write-Host "C++ formatting applied successfully."
    return
}

foreach ($cppFileBatch in Get-FileBatches -Files $cppFiles) {
    $stderrPath = [System.IO.Path]::GetTempFileName()
    $stdoutPath = [System.IO.Path]::GetTempFileName()
    try {
        $clangFormatArguments = @("--dry-run", "--Werror", "-style=file") + $cppFileBatch
        $clangFormatProcess = Start-Process `
            -FilePath $clangFormat `
            -ArgumentList $clangFormatArguments `
            -NoNewWindow `
            -Wait `
            -PassThru `
            -RedirectStandardOutput $stdoutPath `
            -RedirectStandardError $stderrPath
        if ($clangFormatProcess.ExitCode -ne 0) {
            $failureDetails = @(Get-Content -LiteralPath $stderrPath -ErrorAction SilentlyContinue)
            if ($failureDetails.Count -gt 0) {
                Write-Host "C++ formatting drift detected:"
                $failureDetails | ForEach-Object { Write-Host $_ }
            }

            throw "C++ formatting check failed. Run CheckNativeFormat.ps1 -Fix to normalize the C++ formatting contract."
        }
    }
    finally {
        Remove-Item -LiteralPath $stdoutPath -Force -ErrorAction SilentlyContinue
        Remove-Item -LiteralPath $stderrPath -Force -ErrorAction SilentlyContinue
    }
}

Write-Host "C++ formatting check passed."
