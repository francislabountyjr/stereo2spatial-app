# Testing

This contributor guide covers local tests and validation tools for
Stereo2Spatial.

## Test Lanes

Stereo2Spatial uses five validation lanes:

- deterministic C++ tests
- packaged UI automation
- strict C++ static analysis
- repo and release gates
- qualified-machine real packaged generation validation

Choose the narrowest lane that actually covers the change you made.

## Prerequisites

- build tools available on `PATH` from a Visual Studio Developer PowerShell or equivalent environment
- `vstest.console.exe` available on `PATH` or installed under the matching Visual Studio instance
- `clang-format.exe` available on `PATH` or installed under the matching Visual Studio instance
- `PSScriptAnalyzer` `1.25.0` or newer preinstalled for the repo-wide CI gate
- vendored runtime dependencies bootstrapped with `FetchRuntimeDeps.ps1`
- Windows SDK `10.0.17763.0` or newer installed through the active Visual Studio instance

The supported local contract for repo-wide validation is a Visual Studio 2026 / VS18 Developer PowerShell or newer equivalent with `msbuild`, `vstest.console.exe`, `clang-format.exe`, the required Windows SDK, and PowerShell module resolution working without interactive setup during the gate itself.

## GitHub Actions

Pull requests receive automatic checks that do not compile or package the app:

- `Static Checks` validates tracked text, C++ formatting, PowerShell scripts,
  and the Store-submission safeguards.
- `Dependency Review` examines dependency changes in the pull request.
- `Secret Scan` checks pushes and pull requests for committed credentials.

Workflows that compile the Windows app are started manually from the Actions
page:

- `Full Windows Validation` runs the complete `RunCIGate.ps1` build and test
  lane.
- `CodeQL C++ Analysis` builds the app under CodeQL instrumentation.

Automatic checks provide quick pull-request feedback. They do not replace the
local validation expected for the type of change being submitted.

## Documentation-Only Changes

For docs-only changes, run the text-hygiene check:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\CheckTextHygiene.ps1
```

## C++ Formatting

Run the C++ formatting check:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\CheckNativeFormat.ps1
```

Apply the C++ formatting contract in place:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\CheckNativeFormat.ps1 -Fix
```

Use this lane for:

- C++ or C++/WinRT source edits
- backend naming and file-structure churn
- pre-gate cleanup after larger refactors

## Strict C++ Static Analysis

Use this lane when the work is about C++ correctness, warning policy, build-system enforcement, or retiring suppressions. These commands run isolated first-party `/analyze` builds and fail on findings.

Run the app-project static-analysis lane:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\RunNativeStaticAnalysis.ps1 -AnalysisProjects 'Stereo2Spatial/Stereo2Spatial/Stereo2Spatial.vcxproj' -FailOnAnalysisFindings
```

Run the deterministic-test static-analysis lane:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\RunNativeStaticAnalysis.ps1 -AnalysisProjects 'Stereo2Spatial/Stereo2Spatial.Tests/Stereo2Spatial.Tests.vcxproj' -FailOnAnalysisFindings
```

Run the packaged-UI static-analysis lane:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\RunNativeStaticAnalysis.ps1 -AnalysisProjects 'Stereo2Spatial/Stereo2Spatial.PackagedUITests/Stereo2Spatial.PackagedUITests.vcxproj' -FailOnAnalysisFindings
```

Notes:

- static-analysis artifacts and logs are written under `.artifacts/native_static_analysis/`
- the app-only lane is the fastest strict loop while iterating on runtime or warning-cleanup work
- use all three project lanes before calling static-analysis work complete

## Deterministic C++ Tests

Build the deterministic test project:

```powershell
msbuild .\Stereo2Spatial\Stereo2Spatial.Tests\Stereo2Spatial.Tests.vcxproj /t:Rebuild /p:Configuration=Release /p:Platform=x64
```

Run the full deterministic test suite:

```powershell
vstest.console.exe .\Stereo2Spatial\x64\Release\Tests\Stereo2Spatial.Tests.dll /Platform:x64
```

Run a targeted deterministic test slice:

```powershell
vstest.console.exe .\Stereo2Spatial\x64\Release\Tests\Stereo2Spatial.Tests.dll /Platform:x64 /TestCaseFilter:'FullyQualifiedName~ModelBundleValidationTests'
```

Use this lane for:

- persistence and state logic
- worker protocol behavior
- model-bundle validation
- per-action generation profile persistence, capability projection, frozen
  inference queue snapshots, and retry behavior
- deterministic non-UI shell behavior

## Packaged UI Automation

Prepare the automation app and packaged UI test project:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\PreparePackagedUIAutomation.ps1
```

What this does:

- rebuilds the app in `Automation|x64`
- rebuilds the packaged UI test project
- registers the automation loose-file package

Run a targeted packaged UI test:

```powershell
vstest.console.exe .\Stereo2Spatial\x64\Automation\PackagedUITests\Stereo2Spatial.PackagedUITests.dll /Platform:x64 /TestCaseFilter:'FullyQualifiedName~RegisteredPackagedAppLaunchesShellWindow'
```

Use this lane for:

- section navigation and settings persistence
- packaged shell launch behavior
- library, queue, activity, and playback UI workflows
- the primary Queue/Regenerate path and the single-track and bulk generation
  settings gear paths
- staged generation presets and model-gated mix-style controls
- end-to-end packaged shell behavior that depends on package identity or app lifecycle

## Manual Store Screenshot Capture

Use the dedicated screenshot automation wrapper when you need consistent Microsoft Store listing assets from the packaged app:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\CaptureStoreScreenshots.ps1 -Width 3840 -Height 2160 -Sections Library,Queue,History,Settings
```

What this does:

- rebuilds the automation app and packaged UI test project
- registers the automation loose-file package
- runs only the manual screenshot capture test
- saves app-window PNGs under `.artifacts\store_screenshots\<timestamp>`

For repeated capture passes against the same already-prepared build, skip the rebuild and re-registration work:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\CaptureStoreScreenshots.ps1 -SkipPrepare -Width 3840 -Height 2160 -Sections Library,Queue,History,Settings
```

Optional parameters:

- `-OutputRoot` to choose a stable output directory
- `-Sections` to capture a subset of sections in a fixed order
- `-AppUserModelId` when you need to target a specific packaged app identity override
- `-SkipPrepare` to reuse the current automation build and package registration when they are already current

Production behavior:

- this flow is opt-in only and is excluded from `RunCIGate.ps1` and `RunReleaseGate.ps1`
- direct packaged UI test runs do not capture screenshots unless `STEREO2SPATIAL_STORE_SCREENSHOTS_OUTPUT_DIR` is explicitly set
- `-SkipPrepare` fails fast if the packaged UI test assembly is missing or the default automation package is not currently registered
- use a reduced resolution first when validating a new capture sequence, then rerun at 4K for the final assets

## Repo-Wide Gates

Run the CI gate:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\RunCIGate.ps1
```

Run the release gate:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\RunReleaseGate.ps1
```

Use these lanes for:

- pre-merge confidence on meaningful product changes
- packaging changes
- runtime changes
- release-significant changes

The repo gates build the deterministic test project and packaged UI test project with the stable serialized compiler configuration by default (`BuildProjectReferences=false`, `CL_MPCount=1`, `UseMultiToolTask=false`, `MultiProcessorCompilation=false`, `/m:1`).
For the packaged app project, the supported automatic recovery behavior is one retry after deleting known transient intermediates (`pch.pch`, `vc145.pdb`, `vc145.idb`). No broader automatic cleanup or retry behavior is part of the supported contract.

## Real Packaged Generation Validation

The expensive real-generation lane stays outside the default gates.

Run it directly:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\RunManualGPUGenerationValidation.ps1 -ModelBundlePath 'E:\path\to\model'
```

To stage a specific input file instead of the generated test signal:

```powershell
$env:STEREO2SPATIAL_REAL_INPUT_AUDIO = 'E:\path\to\input.wav'
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\RunManualGPUGenerationValidation.ps1 -ModelBundlePath 'E:\path\to\model'
Remove-Item Env:STEREO2SPATIAL_REAL_INPUT_AUDIO
```

The override accepts any input format supported by the generation decoder and
must point to an existing file.

To verify conditioned generation on a compatible V2 bundle, select an app-owned
preset in the same packaged CUDA lane:

```powershell
$env:STEREO2SPATIAL_REAL_MIX_STYLE_PRESET = 'balanced'
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\RunManualGPUGenerationValidation.ps1 -ModelBundlePath 'E:\path\to\model'
Remove-Item Env:STEREO2SPATIAL_REAL_MIX_STYLE_PRESET
```

The packaged test selects the preset through the Settings UI, verifies that the
queued vector has the model's expected dimension, and requires the completed
history status to report CUDA. Without the environment variable, the same lane
asserts the explicit unconditioned default.

Or through the release gate:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\RunReleaseGate.ps1 -RealGenerationModelBundlePath 'E:\path\to\model'
```

Use this lane for:

- final release signoff for generation-sensitive changes
- real GPU validation on a qualified machine
- worker or model-residency changes that must be proven in the packaged app

Real model-forward qualification must use CUDA. Deterministic config, database,
protocol, and windowing tests can run without a GPU, but do not substitute a CPU
model forward for the qualified generation lane. For architecture changes, run
the lane once with a V2 waveform bundle and once with a V1 EAR-VAE bundle.

## Choosing The Right Lane

- Documentation-only change:
  - text hygiene
- Deterministic logic change:
  - deterministic test slice
- Runtime, warning-policy, or build-enforcement change:
  - strict C++ static-analysis lane, then CI gate
- Packaged UI or navigation change:
  - packaged UI automation slice
- Broad product change:
  - CI gate
- Release-significant or runtime change:
  - CI gate plus release gate
- Real packaged generation change:
  - release gate plus real packaged generation validation

## Common Outputs

- deterministic test assembly:
  - `Stereo2Spatial\x64\Release\Tests\Stereo2Spatial.Tests.dll`
- packaged UI automation assembly:
  - `Stereo2Spatial\x64\Automation\PackagedUITests\Stereo2Spatial.PackagedUITests.dll`

## Related Docs

- [LocalDevelopment.md](./LocalDevelopment.md)
- [ModelsAndAssets.md](./ModelsAndAssets.md)
- [Troubleshooting.md](./Troubleshooting.md)
- [ReleaseValidation.md](./ReleaseValidation.md)
