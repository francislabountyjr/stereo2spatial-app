@{
    WarningSuppressions = @{
        "Stereo2Spatial/Stereo2Spatial/Stereo2Spatial.vcxproj" = @(
            @{
                Id = "4251"
                Justification = "WinUI and C++/WinRT-facing app types still expose STL-backed members across the packaged DLL boundary."
            }
            @{
                Id = "4267"
                Path = "Backend/Model/BinauralRenderer.cpp"
                Justification = "LibTorch 2.10 still instantiates MSVC STL narrowing warnings through external template chains in this torch-hosting translation unit, so the exception is kept local instead of project-wide."
            }
            @{
                Id = "4267"
                Path = "Backend/Model/EarVaeModel.cpp"
                Justification = "LibTorch 2.10 still instantiates MSVC STL narrowing warnings through external template chains in this torch-hosting translation unit, so the exception is kept local instead of project-wide."
            }
            @{
                Id = "4267"
                Path = "Backend/Model/EarVaeModelManager.cpp"
                Justification = "LibTorch 2.10 still instantiates MSVC STL narrowing warnings through external template chains in this torch-hosting translation unit, so the exception is kept local instead of project-wide."
            }
            @{
                Id = "4267"
                Path = "Backend/Model/EarVaeWeights.cpp"
                Justification = "LibTorch 2.10 still instantiates MSVC STL narrowing warnings through external template chains in this torch-hosting translation unit, so the exception is kept local instead of project-wide."
            }
            @{
                Id = "4267"
                Path = "Backend/Model/HrtfBank.cpp"
                Justification = "LibTorch 2.10 still instantiates MSVC STL narrowing warnings through external template chains in this torch-hosting translation unit, so the exception is kept local instead of project-wide."
            }
            @{
                Id = "4267"
                Path = "Backend/Model/SafeTensorsTensorLoader.cpp"
                Justification = "LibTorch 2.10 still instantiates MSVC STL narrowing warnings through external template chains in this torch-hosting translation unit, so the exception is kept local instead of project-wide."
            }
            @{
                Id = "4267"
                Path = "Backend/Model/SpatialDiTModel.cpp"
                Justification = "LibTorch 2.10 still instantiates MSVC STL narrowing warnings through external template chains in this torch-hosting translation unit, so the exception is kept local instead of project-wide."
            }
            @{
                Id = "4267"
                Path = "Backend/Model/SpatialDiTModelManager.cpp"
                Justification = "LibTorch 2.10 still instantiates MSVC STL narrowing warnings through external template chains in this torch-hosting translation unit, so the exception is kept local instead of project-wide."
            }
            @{
                Id = "4267"
                Path = "Backend/Model/SpatialDiTWeights.cpp"
                Justification = "LibTorch 2.10 still instantiates MSVC STL narrowing warnings through external template chains in this torch-hosting translation unit, so the exception is kept local instead of project-wide."
            }
            @{
                Id = "4267"
                Path = "Backend/Model/Stereo2SpatialPipeline.cpp"
                Justification = "LibTorch 2.10 still instantiates MSVC STL narrowing warnings through external template chains in this torch-hosting translation unit, so the exception is kept local instead of project-wide."
            }
            @{
                Id = "4267"
                Path = "Backend/Model/TorchDevice.cpp"
                Justification = "LibTorch 2.10 still instantiates MSVC STL narrowing warnings through external template chains in this torch-hosting translation unit, so the exception is kept local instead of project-wide."
            }
            @{
                Id = "4267"
                Path = "Backend/Model/WeightsOnlyArchive.cpp"
                Justification = "LibTorch 2.10 still instantiates MSVC STL narrowing warnings through external template chains in this torch-hosting translation unit, so the exception is kept local instead of project-wide."
            }
            @{
                Id = "4267"
                Path = "Backend/Model/WeightsOnlyStateDict.cpp"
                Justification = "LibTorch 2.10 still instantiates MSVC STL narrowing warnings through external template chains in this torch-hosting translation unit, so the exception is kept local instead of project-wide."
            }
            @{
                Id = "4267"
                Path = "Runtime/NativeGenerationRuntime.cpp"
                Justification = "LibTorch 2.10 still instantiates MSVC STL narrowing warnings through external template chains in this runtime translation unit, so the exception is kept local instead of project-wide."
            }
            @{
                Id = "4275"
                Justification = "C++/WinRT and Windows SDK inheritance patterns still trigger DLL-interface warnings around first-party wrapper types."
            }
            @{
                Id = "4702"
                Justification = "Coroutine and WinRT adapter code paths still produce false-positive unreachable-code noise in first-party translation units."
            }
            @{
                Id = "4996"
                Justification = "Supported CRT, Windows SDK, and SQLite integration paths still rely on APIs that trigger deprecation wrappers."
            }
        )
        "Stereo2Spatial/Stereo2Spatial.Tests/Stereo2Spatial.Tests.vcxproj" = @(
            @{
                Id = "4996"
                Justification = "C++ test infrastructure still relies on supported SDK and CRT APIs that trigger deprecation wrappers."
            }
        )
        "Stereo2Spatial/Stereo2Spatial.PackagedUITests/Stereo2Spatial.PackagedUITests.vcxproj" = @(
            @{
                Id = "4996"
                Justification = "Packaged UI test support code still uses supported SDK and CRT APIs that trigger deprecation wrappers."
            }
        )
    }
    AnalysisBuilds = @(
        @{
            Description = "Static analysis build for packaged app"
            ProjectPath = "Stereo2Spatial/Stereo2Spatial/Stereo2Spatial.vcxproj"
            Configuration = "Release"
            Platform = "x64"
            PackageIdentityChannel = "Store"
        }
        @{
            Description = "Static analysis build for deterministic C++ tests"
            ProjectPath = "Stereo2Spatial/Stereo2Spatial.Tests/Stereo2Spatial.Tests.vcxproj"
            Configuration = "Release"
            Platform = "x64"
            PackageIdentityChannel = "Store"
            BuildProjectReferences = $false
        }
        @{
            Description = "Static analysis build for packaged UI tests"
            ProjectPath = "Stereo2Spatial/Stereo2Spatial.PackagedUITests/Stereo2Spatial.PackagedUITests.vcxproj"
            Configuration = "Automation"
            Platform = "x64"
            BuildProjectReferences = $false
        }
    )
}
