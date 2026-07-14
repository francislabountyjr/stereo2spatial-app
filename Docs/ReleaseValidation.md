# Release Validation

This maintainer guide describes the validation and release-signoff process.

## Machine Safety

Not every validation lane has the same package-isolation properties.

- normal development registration uses the dev identity `Stereo2Spatial.Dev`
- UI automation registration uses `Stereo2Spatial.Automation`
- release-significant packaged validation uses the isolated identity `Stereo2Spatial.CI`
- only the final submission build uses the Store identity `FrancisLaBounty.Stereo2Spatial`

Package-isolation rule:

- local and automated validation must not register or replace the Store identity
- the Store identity is reserved for creating the final submission artifact

Reason:

- `RunCIGate.ps1`, `RunReleaseGate.ps1`, and `RunManualGPUGenerationValidation.ps1` register the CI manifest for packaged validation
- those scripts scope cleanup to the repo loose-file install location
- the CI manifest has the same release behavior without sharing the production package identity or build output

## Validation Ladder

### 1. Targeted local validation while iterating

Run the narrowest deterministic build or test slice that covers the change you are making.

Use this for:

- shell-state changes
- worker protocol changes
- persistence changes
- packaged UI interaction changes
- documentation-only changes that only need text hygiene checks

### 2. Strict C++ static analysis

Run the app-project lane:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\RunNativeStaticAnalysis.ps1 -AnalysisProjects 'Stereo2Spatial/Stereo2Spatial/Stereo2Spatial.vcxproj' -FailOnAnalysisFindings
```

Use this when the change is about:

- C++ warning cleanup or suppression retirement
- worker/runtime correctness changes
- build-system or C++ gate changes
- release-significant C++ refactors that should clear the strict first-party `/analyze` lane before broader validation

For full static-analysis signoff, also run the deterministic-test and packaged-UI project variants documented in [Testing.md](./Testing.md).

### 3. Repo CI gate

Run:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\RunCIGate.ps1
```

This is the repo-wide validation baseline. It bootstraps vendored runtime deps, checks text hygiene, lints PowerShell, builds the packaged app and both test projects, runs deterministic C++ tests plus packaged UI automation, and audits packaged dependency resolution.
It is expected to succeed from a clean checkout or after stale intermediates are discarded; the gate rebuilds every C++ project instead of relying on incremental test-project state.
The deterministic test project and packaged UI test project are built in their supported serialized configuration by default (`BuildProjectReferences=false`, `CL_MPCount=1`, `UseMultiToolTask=false`, `MultiProcessorCompilation=false`, `/m:1`). For the packaged app project, the supported automatic recovery behavior is one serialized-compiler retry after cleaning known transient intermediates (`pch.pch`, `vc145.pdb`, `vc145.idb`).

### 4. Packaged release gate

Run:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\RunReleaseGate.ps1
```

This lane uses the isolated CI package identity, so it does not replace an installed Store release.

Run this for release-significant changes, especially:

- packaging changes
- playback/runtime changes
- generation/runtime changes
- launch or worker-mode changes
- Store-release mechanics

### 5. Packaged real-generation hardware lane

Run:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\RunReleaseGate.ps1 -RealGenerationModelBundlePath 'E:\path\to\model'
```

Run this on a qualified GPU machine for:

- final release signoff
- real generation/runtime changes
- worker protocol or model residency changes
- model install/selection changes that could affect the packaged generation path

Compatibility wrapper:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\RunManualGPUGenerationValidation.ps1 -ModelBundlePath 'E:\path\to\model'
```

### 6. Store package and certification validation

Build the submission package:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\BuildStoreSubmission.ps1 -Version <Major.Minor.Build.Revision>
```

Run WACK:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\RunStoreCertificationValidation.ps1 -Version <Major.Minor.Build.Revision>
```

The submission build uses an isolated clean output, verifies the identity inside
the `.msixupload` against the checked-in Store policy, and extracts that exact
nested package under `Validated\`. The certification script reads
`release_evidence.json`, verifies the recorded hashes, and runs WACK against the
extracted package. Certification uses the existing validated artifact by default;
pass `-BuildStorePackage` only when a new submission build is intentionally required.
Do not substitute a package from a `_Test` directory or select
an artifact by modification time; that may certify different bytes than Partner
Center receives.

These steps belong on the submission machine because they depend on Store association and local certification tooling.

## Release Signoff Expectations

Do not call a build release-ready without:

- green `RunCIGate.ps1`
- green `RunReleaseGate.ps1`
- green strict C++ static-analysis lanes when the release changes runtime behavior, warning policy, build-safety infrastructure, or suppression baselines
- green packaged real-generation validation on a qualified machine when the release touches generation/runtime behavior or when doing final submission signoff
- CUDA generation evidence for both a V2 waveform/direct-binaural bundle and a
  V1 EAR-VAE/speaker-layout bundle when shared model or sampler code changes
- packaged startup checkpoints within the documented budget when the release changes launch, startup recovery, shell initialization, or early projection behavior
- successful Store package creation with an explicit version
- successful WACK validation for the submission build
- current public-facing docs and support/security routing

## Evidence To Keep

Keep the release evidence easy to audit:

- gate pass output or logs
- static-analysis logs under `.artifacts/native_static_analysis/` when C++ static analysis was part of the release-signoff scope
- the exact version submitted
- packaged real-generation validation result and model bundle revision used
- retained `.appxsym` symbol package for the exact submitted version
- `release_evidence.json` emitted by `BuildStoreSubmission.ps1`, including the
  validated nested-package identity and artifact hashes
- WACK report path
- any store-specific submission notes that belong in the local ignored prep file

## Script Entry Points

The canonical public entry points for validation and release work live under [`Scripts/Windows/`](../Scripts/Windows). Use a Visual Studio Developer PowerShell or equivalent environment with `msbuild`, `vstest.console.exe`, and the required PowerShell modules already available on `PATH`.
The supported local contract for these entry points is Visual Studio 2026 / VS18 or newer equivalent tooling with Windows SDK `10.0.17763.0` or newer installed.

## Related Docs

- [LocalDevelopment.md](./LocalDevelopment.md)
- [Testing.md](./Testing.md)
- [ModelsAndAssets.md](./ModelsAndAssets.md)
- [Troubleshooting.md](./Troubleshooting.md)
