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

Stereo2Spatial is a Windows app that turns stereo music into spatial or binaural
audio. Generation and playback run locally on your PC.

## Download

Install Stereo2Spatial from the Microsoft Store using the badge above. The app is
free to download and supports x64 PCs running Windows 10 version 1809 or later,
or Windows 11.

Model weights are downloaded separately from inside the app when you choose a
model.

## Features

- Generate direct binaural audio for headphones with the recommended V2 model.
- Generate 7.1.4 speaker-layout audio with compatible V1 models and optionally
  create a headphone version.
- Choose sound-style presets or make custom adjustments when the selected model
  supports them.
- Queue individual tracks or larger selections and review completed jobs in the
  generation history.
- Compare the source and generated versions with built-in playback controls.
- Manage recommended downloads and compatible local model bundles from the app.
- Keep audio processing, generated files, settings, and diagnostics on your PC.

## Models

V2 is the recommended model family. Its two-channel output is ready for binaural
listening without a separate rendering step. V1 remains supported for existing
7.1.4 models and workflows.

Generation uses the model's recommended settings by default. The gear button next
to a queue or regenerate action lets you adjust the sampler, number of steps, and
available sound-style controls for that action. You can save named presets for
settings you reuse often.

See [Models And Assets](./Docs/ModelsAndAssets.md) for supported bundle formats,
model downloads, headphone-rendering assets, and generated-file locations.

## Development

The sections below are for contributors building or validating the app from
source. You do not need these tools to install Stereo2Spatial from the Store.

### Architecture

Stereo2Spatial is a packaged WinUI 3 and C++/WinRT desktop application. Generation
and playback run in separate local worker processes so demanding media and GPU
work does not block the main interface.

See [Architecture](./Docs/Architecture.md) for process boundaries, runtime
responsibilities, and contributor guidelines.

### Repository Layout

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

### Building From Source

#### Prerequisites

- Windows 10 1809+ or Windows 11
- Visual Studio 2026 or newer with desktop C++ and WinUI workloads
- PowerShell
- NVIDIA GPU and current driver (only when qualifying the real packaged generation path)

#### Bootstrap Dependencies

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\FetchRuntimeDeps.ps1
```

#### Build

Use a Visual Studio Developer PowerShell or equivalent environment with `msbuild` on `PATH`.

```powershell
msbuild .\Stereo2Spatial\Stereo2Spatial.sln /restore /p:RestorePackagesConfig=true /p:Configuration=Release /p:Platform=x64
```

#### Run Locally

Stereo2Spatial is a packaged WinUI 3 app. After building, register and launch the loose-file dev package instead of running the raw executable directly:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\RegisterDevPackage.ps1 -ManifestPath .\Stereo2Spatial\x64\Release\AppxManifest.xml -Launch
```

`RegisterDevPackage.ps1` is also the supported dev update path. It preserves prior package state and downloaded managed models when possible during re-registration.

For the full packaged local-dev loop, startup checkpoint inspection, and state-reset workflow, see [Docs/LocalDevelopment.md](./Docs/LocalDevelopment.md).

#### Validate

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

### Testing

- Deterministic C++ tests live in `Stereo2Spatial/Stereo2Spatial.Tests`.
- Packaged UI automation lives in `Stereo2Spatial/Stereo2Spatial.PackagedUITests`.
- Shared C++ test support lives in `Stereo2Spatial/Stereo2Spatial.TestSupport`.
- `CheckTextHygiene.ps1` covers documentation and tracked-text validation.
- `CheckNativeFormat.ps1` covers the C++ formatting contract.
- The automatic `Static Checks` workflow runs text hygiene, C++ formatting,
  PowerShell analysis, and Store-submission safeguard tests without building the
  app.
- `RunNativeStaticAnalysis.ps1` provides the strict first-party C++ static-analysis lane for the app, deterministic tests, and packaged UI tests.
- The manual `Full Windows Validation` workflow runs `RunCIGate.ps1`, which
  covers deterministic C++ tests, packaged UI automation, and packaged
  dependency auditing.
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

Stereo2Spatial is licensed under the Apache License 2.0. See [LICENSE](./LICENSE).
