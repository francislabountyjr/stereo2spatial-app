# Stereo2Spatial

<p align="center">
  <img src="./Stereo2Spatial/Stereo2Spatial/Assets/Wide310x150Logo.scale-200.png" alt="Stereo2Spatial logo" width="420" />
</p>

<p align="center">
  <a href="https://get.microsoft.com/installer/download/9PJ6R7RQDVP1?referrer=appbadge&cid=app-github-readme" target="_self">
    <img src="https://get.microsoft.com/images/en-us%20dark.svg" width="200" alt="Download from Microsoft" />
  </a>
</p>

<p align="center">
  <a href="https://stereo2spatial.francislabounty.com/">App Homepage</a> | <a href="https://francislabounty.com/blog/stereo2spatial">Case Study</a>
</p>

Stereo2Spatial is a WinUI 3 desktop application for Windows that converts stereo audio into spatial and binaural outputs using local inference, model management, and playback workflows.

## Highlights

- Packaged Windows desktop app built with WinUI 3 and C++/WinRT
- Local-first generation and playback pipeline with no cloud dependency for normal use
- Brokered generation and playback workers to isolate heavy execution from the UI process
- V2 waveform/direct-binaural and V1 EAR-VAE/7.1.4 model-bundle support
- Optional app-owned mix-style presets and controls for compatible V2 models, with unconditioned generation as the default
- Training-aligned timestep-major inference by default, with window-major comparison mode
- Library indexing, queue/history management, model inventory, and diagnostics export
- Microsoft Store as the only production release channel (will always be free to download and use)

## Project Status

- Active Windows desktop application repository
- The latest Microsoft Store release is the supported production distribution
- Windows only
- x64 packaged deployment for the current release line

## Architecture

Stereo2Spatial ships as a packaged shell plus worker modes:

- The shell owns UI, settings, state projection, persistence, queue/history, and startup recovery.
- The generation worker owns model residency, decode, inference, and generation execution.
- The playback worker owns playback execution and transport callbacks.
- Inputs, model bundles, generated artifacts, and diagnostics remain local to the device.

See [Docs/Architecture.md](./Docs/Architecture.md) for the current runtime topology and production invariants.

## Repository Layout

- [`Stereo2Spatial/`](./Stereo2Spatial)
  Windows solution, packaged app project, packaged UI tests, and deterministic C++ tests
- [`Scripts/Windows/`](./Scripts/Windows)
  dependency bootstrap, CI, release, packaging, and certification scripts
- [`Docs/`](./Docs)
  public architecture and release/validation documentation
- [`Assets/`](./Assets)
  bundled runtime assets such as HRTF data
- [`ThirdParty/`](./ThirdParty)
  third-party notices and vendored runtime manifests

## Getting Started

### Prerequisites

- Windows 10 1809+ or Windows 11
- Visual Studio 2026 or newer with desktop C++ and WinUI workloads
- PowerShell
- NVIDIA GPU and current driver (only when qualifying the real packaged generation path)

### Bootstrap Dependencies

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\FetchRuntimeDeps.ps1
```

### Build

Use a Visual Studio Developer PowerShell or equivalent environment with `msbuild` on `PATH`.

```powershell
msbuild .\Stereo2Spatial\Stereo2Spatial.sln /restore /p:RestorePackagesConfig=true /p:Configuration=Release /p:Platform=x64
```

### Run Locally

Stereo2Spatial is a packaged WinUI 3 app. After building, register and launch the loose-file dev package instead of running the raw executable directly:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\RegisterDevPackage.ps1 -ManifestPath .\Stereo2Spatial\x64\Release\AppxManifest.xml -Launch
```

`RegisterDevPackage.ps1` is also the supported dev update path. It preserves prior package state and downloaded managed models when possible during re-registration.

For the full packaged local-dev loop, startup checkpoint inspection, and state-reset workflow, see [Docs/LocalDevelopment.md](./Docs/LocalDevelopment.md).

### Validate

Repo-wide CI gate:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\RunCIGate.ps1
```

Strict first-party C++ static-analysis lane:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\RunNativeStaticAnalysis.ps1 -AnalysisProjects 'Stereo2Spatial/Stereo2Spatial/Stereo2Spatial.vcxproj' -FailOnAnalysisFindings
```

Local release gate:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\RunReleaseGate.ps1
```

Qualified-machine real packaged generation lane:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\RunReleaseGate.ps1 -RealGenerationModelBundlePath 'E:\path\to\model'
```

Compatibility wrapper:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\RunManualGPUGenerationValidation.ps1 -ModelBundlePath 'E:\path\to\model'
```

See [Docs/ReleaseValidation.md](./Docs/ReleaseValidation.md) for the validation ladder and release-signoff expectations.

For targeted local test slices, see [Docs/Testing.md](./Docs/Testing.md).

### Models And Assets

The repository does not ship production model weights. The app validates local
and approved Hugging Face bundles. Its model catalog identifies V2 waveform
models and V1 EAR-VAE models before download or selection. Two-channel V2 output
is written directly as binaural audio; V1 speaker-layout output can use an HRTF
for binaural rendering. For bundle contracts, catalog policy, HRTF behavior, and
output locations, see [Docs/ModelsAndAssets.md](./Docs/ModelsAndAssets.md).

### Queueing Generation

The main `Queue` or `Regenerate` action uses the current generation defaults from
Settings. The adjacent gear button opens staged settings for that action, whether
queueing one track or all selected tracks. It can override the sampler, step
count, and optional mix-style conditioning without changing the global defaults.

The gear dialog starts from the current Settings values until a custom generation
is confirmed. Later opens restore the last confirmed custom values. Named
generation presets can also be saved, reused, and deleted; they are stored in the
app's local settings and are not part of a model bundle.

Seed, sampling order, device preference, and artifact policy remain global
Settings. Mix-style choices and controls appear only when the selected model
reports a conditioning layout the app supports. When a job is queued, its
sampler, steps, mix conditioning, seed, sampling order, and artifact decisions
are frozen. `Retry` reuses that snapshot even if Settings or a saved preset has
since changed. Device preference remains a global execution-time choice.

## Testing

- Deterministic C++ tests live in `Stereo2Spatial/Stereo2Spatial.Tests`.
- Packaged UI automation lives in `Stereo2Spatial/Stereo2Spatial.PackagedUITests`.
- Shared C++ test support lives in `Stereo2Spatial/Stereo2Spatial.TestSupport`.
- `CheckTextHygiene.ps1` covers documentation and tracked-text validation.
- `CheckNativeFormat.ps1` covers the C++ formatting contract.
- `RunNativeStaticAnalysis.ps1` provides the strict first-party C++ static-analysis lane for the app, deterministic tests, and packaged UI tests.
- `RunCIGate.ps1` covers deterministic C++ tests, packaged UI automation, and packaged dependency auditing.
- `RunReleaseGate.ps1` covers the packaged release-validation lane.

## Documentation

- [Docs/Architecture.md](./Docs/Architecture.md)
- [Docs/LocalDevelopment.md](./Docs/LocalDevelopment.md)
- [Docs/Testing.md](./Docs/Testing.md)
- [Docs/ModelsAndAssets.md](./Docs/ModelsAndAssets.md)
- [Docs/Troubleshooting.md](./Docs/Troubleshooting.md)
- [Docs/ReleaseValidation.md](./Docs/ReleaseValidation.md)
- [CONTRIBUTING.md](./CONTRIBUTING.md)
- [CODE_OF_CONDUCT.md](./CODE_OF_CONDUCT.md)
- [SECURITY.md](./SECURITY.md)
- [SUPPORT.md](./SUPPORT.md)

## Contributing

Use the issue templates for bugs, feature requests, and support questions. Read [CONTRIBUTING.md](./CONTRIBUTING.md) before opening a pull request.

## Security

Do not open public issues for undisclosed vulnerabilities. Use [SECURITY.md](./SECURITY.md) for private reporting instructions.

## Troubleshooting

Common setup, package-registration, testing, model, and Store-certification issues are covered in [Docs/Troubleshooting.md](./Docs/Troubleshooting.md).

## License

Stereo2Spatial is licensed under the MIT License. See [LICENSE](./LICENSE).
