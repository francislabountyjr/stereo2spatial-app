# Troubleshooting

This guide covers common setup, build, packaging, model, and certification
problems.

## Build Tools Not Found

### `MSBuild.exe` not found

Cause:

- you are not in a Visual Studio Developer PowerShell
- Visual Studio or the required C++ workloads are not installed

Fix:

1. open a Visual Studio Developer PowerShell
2. confirm `msbuild` is on `PATH`
3. rerun the build command

Some repo scripts also accept explicit tool overrides such as `-MsBuildPath`.

### `vstest.console.exe` not found

Cause:

- the Visual Studio test platform is not available on `PATH`

Fix:

1. use a Visual Studio Developer PowerShell
2. confirm `vstest.console.exe` resolves
3. rerun the targeted test or gate

Some validation scripts also accept `-VsTestPath`.

## Dependency Bootstrap Problems

### Vendored runtime dependencies are missing

Symptoms:

- build fails because the vendored runtime is missing
- packaged dependency checks fail

Fix:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\FetchRuntimeDeps.ps1
```

That script downloads and verifies the vendored runtime expected by the repo.

### Vendored runtime verification fails

Cause:

- a partial or corrupted dependency download
- local manual edits under `.deps\windows`

Fix:

1. remove the broken extracted dependency directory if needed
2. rerun `FetchRuntimeDeps.ps1`
3. avoid hand-editing vendored runtime content

## Packaged App Launch Problems

### The app builds, but local launch behavior is wrong

Cause:

- you launched the raw executable instead of the registered packaged app

Fix:

Use the packaged dev registration flow:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\RegisterDevPackage.ps1 -ManifestPath .\Stereo2Spatial\x64\Release\AppxManifest.xml -Launch
```

Stereo2Spatial is a packaged WinUI 3 app. Package identity and local state behavior should be exercised through the registered package, not by directly running `Stereo2Spatial.exe`.

### The dev package is stale or registration is confused

Symptoms:

- old loose-file package behavior persists
- package state looks inconsistent after rebuild

Fix:

1. stop any running `Stereo2Spatial` process
2. rebuild
3. rerun `RegisterDevPackage.ps1`

`RegisterDevPackage.ps1` is the supported dev update path and is expected to preserve `LocalState`, `Settings`, and downloaded managed models when possible during re-registration.

If you need a clean reset, remove the package `LocalState` and `Settings` as documented in [LocalDevelopment.md](./LocalDevelopment.md), then re-register. That reset intentionally deletes downloaded managed models and other packaged local state.

## Diagnostics And Startup Problems

### I need to know whether the packaged shell actually started correctly

Use the startup-checkpoint summary script:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\SummarizeStartupCheckpoints.ps1 -Channel Dev
```

To launch and wait for fresh startup checkpoints:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\SummarizeStartupCheckpoints.ps1 -Channel Dev -Launch
```

To check the current startup budgets while launching:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\SummarizeStartupCheckpoints.ps1 -Channel Dev -Launch -WarnIfFinalElapsedMsExceeds 3000 -FailIfFinalElapsedMsExceeds 5000
```

### I cannot find logs

The packaged app writes diagnostics logs under:

- `LocalState\logs`

Resolve the package data root first:

```powershell
$pkg = Get-AppxPackage -Name 'Stereo2Spatial.Dev'
$dataRoot = Join-Path $env:LOCALAPPDATA ("Packages\" + $pkg.PackageFamilyName)
$dataRoot
```

## Deterministic Test And Automation Problems

### Packaged UI automation fails before the app even starts

Cause:

- the automation package and packaged UI test build were not prepared first

Fix:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\PreparePackagedUIAutomation.ps1
```

Then run the targeted packaged UI test assembly documented in [Testing.md](./Testing.md).

### I only changed deterministic logic and do not want to run full gates

Fix:

- build and run the deterministic test slice directly
- use packaged UI automation only for packaged shell behavior
- save `RunCIGate.ps1` and `RunReleaseGate.ps1` for broader confidence or release-significant work

## Model And HRTF Problems

### The selected model bundle is rejected

Check the bundle directory for the required files:

```text
config.json
model.safetensors
```

V1 `legacy_vae` bundles also require:

```text
vae/ear_vae_v2.json
vae/ear_vae_v2_48k.pyt
```

V2 `waveform` bundles must not depend on those VAE files. If required files are
missing, the bundle is incomplete; contradictory architecture/output metadata or
an invalid runtime contract makes it invalid.

See [ModelsAndAssets.md](./ModelsAndAssets.md) for the full model contract.

### The recommended model download fails

Common causes:

- network access to Hugging Face is unavailable
- free disk space is insufficient
- the downloaded repository revision or file manifest does not match the approved pinned policy

Fix:

1. confirm network access
2. confirm sufficient free disk space
3. retry the download
4. if the failure persists, inspect diagnostics logs under `LocalState\logs`

### A downloaded managed model disappeared after a dev update

Cause:

- the package was manually removed or reset instead of being updated through `RegisterDevPackage.ps1`
- `LocalState` was deleted as part of a local reset

Fix:

1. use `RegisterDevPackage.ps1` for normal rebuild and re-registration
2. avoid deleting `LocalState` unless you intentionally want to remove downloaded models and other packaged local state
3. if `LocalState` was already removed, redownload the managed model

### An imported HRTF folder is rejected

Check that the folder contains:

- `metadata.json`
- `hrtf_bank.safetensors`

The metadata must describe a supported Stereo2Spatial HRTF asset. Invalid or incomplete HRTF folders are rejected during import.

Direct-binaural V2 models do not use an HRTF. The HRTF selection applies only to
speaker-layout output such as the V1 7.1.4 model.

## Store Packaging And Certification Problems

### `Package.StoreAssociation.xml` is missing

This is expected on machines that are not set up for actual Store submission.

The Store submission build intentionally refuses to proceed without:

- `Stereo2Spatial\Stereo2Spatial\Package.StoreAssociation.xml`

Fix:

- associate the app with the reserved Microsoft Store listing in Visual Studio on the submission machine
- rerun the Store packaging flow

### WACK fails to start

Cause:

- `appcert.exe` is not installed
- PowerShell is not running elevated

Fix:

1. install the Windows App Certification Kit if needed
2. reopen PowerShell as Administrator
3. rerun the certification script

The certification entry point is:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\RunStoreCertificationValidation.ps1 -Version <Major.Minor.Build.Revision>
```

### Partner Center reports an invalid package identity

Do not rename the upload or submit a package copied from a build output folder.
Partner Center validates the package embedded inside the `.msixupload`, which can
differ from a separately emitted test package if stale build intermediates were
reused.

Delete the rejected upload and rerun the canonical submission build. The build
uses a clean isolated output and fails unless the nested package name,
publisher, version, and architecture match the immutable Store policy. It also
writes hashes and the exact WACK package to `release_evidence.json`.

Run WACK through `RunStoreCertificationValidation.ps1 -Version ...`; do not point
WACK at an arbitrary or newest `.msix` file.

## When To Escalate

Escalate beyond local troubleshooting when:

- a fresh dependency bootstrap still fails integrity verification
- a validated model bundle passes structural checks but fails packaged real-generation validation
- packaged startup checkpoints never publish after a clean rebuild and re-registration
- Store packaging fails on the properly configured submission machine

At that point, capture:

- the exact command you ran
- the relevant diagnostics log path
- the exact model bundle path or package path involved
- the failing test name or gate step

## Related Docs

- [README.md](../README.md)
- [LocalDevelopment.md](./LocalDevelopment.md)
- [Testing.md](./Testing.md)
- [ModelsAndAssets.md](./ModelsAndAssets.md)
- [ReleaseValidation.md](./ReleaseValidation.md)
