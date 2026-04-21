# Local Development

This guide is for building, registering, launching, and iterating on Stereo2Spatial locally.

## Development Mode

Stereo2Spatial is a packaged WinUI 3 desktop application. For normal local development, use the registered packaged app instead of launching the raw `Stereo2Spatial.exe` directly.

Packaged registration matters because it exercises the real package identity, local state location, storage APIs, and picker behavior.

## Package Identity Safety

Normal local development uses the dev package identity, not the Store submission identity.

- the repo's normal dev manifest is `Stereo2Spatial.Dev`
- the repo's UI automation manifest is `Stereo2Spatial.Automation`
- the Store submission manifest is `FrancisLaBounty.Stereo2Spatial`

Practical rule:

- `RegisterDevPackage.ps1` is the safe workstation path when you also keep a separate Store-identity install or registration on the machine
- do not use Store-identity validation lanes as part of the normal edit-build-run loop on the same workstation if you need that separate Store-identity install or registration to remain untouched

Why this is safe for day-to-day dev:

- `RegisterDevPackage.ps1` only removes loose-file packages that were registered from inside this repo root
- it does not target arbitrary installed packages elsewhere on the machine
- it preserves repo package `LocalState`, `Settings`, and downloaded managed models when possible during re-registration

Why Store validation is different:

- `RunCIGate.ps1`, `RunReleaseGate.ps1`, and `RunManualGPUGenerationValidation.ps1` build and register the Store identity for packaged Store validation
- those lanes clean up the repo loose-file registration afterward, but they operate on the Store submission package identity
- use those Store-identity lanes on CI, a disposable VM, or a dedicated release-validation machine if you also keep a separate Store-identity install or registration on the machine and want strict non-interference

## Prerequisites

- Windows 10 1809+ or Windows 11
- Visual Studio 2026 / VS18 or newer with desktop C++ and WinUI workloads
- Windows SDK `10.0.17763.0` or newer installed through that Visual Studio instance
- PowerShell
- A Visual Studio Developer PowerShell or equivalent environment with `msbuild` on `PATH`
- `vstest.console.exe` available from the same Visual Studio installation when running local test lanes or repo gates

## First-Time Setup

### 1. Bootstrap Vendored Runtime Dependencies

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\FetchRuntimeDeps.ps1
```

Expected result:

- the vendored LibTorch runtime is downloaded and verified under `.deps\windows\...`

### 2. Build The Packaged App

```powershell
msbuild .\Stereo2Spatial\Stereo2Spatial.sln /restore /t:Rebuild /p:RestorePackagesConfig=true /p:Configuration=Release /p:Platform=x64
```

Expected result:

- the packaged app is built under `Stereo2Spatial\x64\Release\`
- the generated loose-file package manifest exists at `Stereo2Spatial\x64\Release\AppxManifest.xml`

### 3. Register And Launch The Dev Package

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\RegisterDevPackage.ps1 -ManifestPath .\Stereo2Spatial\x64\Release\AppxManifest.xml -Launch
```

What this does:

- stops any running `Stereo2Spatial` process
- unregisters earlier loose-file packages that were installed from this repo
- preserves prior package `LocalState`, `Settings`, and downloaded managed models when possible
- registers the new loose-file package
- optionally launches the packaged app

## Normal Edit / Build / Run Loop

After code changes:

1. rebuild the app
2. re-register the package
3. launch the packaged app again

Build:

```powershell
msbuild .\Stereo2Spatial\Stereo2Spatial.sln /restore /t:Rebuild /p:RestorePackagesConfig=true /p:Configuration=Release /p:Platform=x64
```

Re-register and launch:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\RegisterDevPackage.ps1 -ManifestPath .\Stereo2Spatial\x64\Release\AppxManifest.xml -Launch
```

If you only want to register without launching:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\RegisterDevPackage.ps1 -ManifestPath .\Stereo2Spatial\x64\Release\AppxManifest.xml
```

## Launching The Registered Dev App

If the dev package is already registered, you can launch it without rebuilding:

```powershell
$pkg = Get-AppxPackage -Name 'Stereo2Spatial.Dev'
Start-Process explorer.exe ("shell:AppsFolder\" + $pkg.PackageFamilyName + "!App")
```

## Startup Checkpoints

Stereo2Spatial records shell startup checkpoints into the diagnostics session log. This is the quickest public way to confirm that the packaged shell reached the initial snapshot.

Show the most recent dev-package startup checkpoints:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\SummarizeStartupCheckpoints.ps1 -Channel Dev
```

Launch the dev package and wait for a fresh startup checkpoint sequence:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\SummarizeStartupCheckpoints.ps1 -Channel Dev -Launch
```

For startup-sensitive work, use the checkpoint script with explicit budgets. The current working budgets for packaged shell startup are:

- warning when `initial_snapshot_published` exceeds `3000 ms`
- investigate before signoff when `initial_snapshot_published` exceeds `5000 ms`

Example:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\SummarizeStartupCheckpoints.ps1 -Channel Dev -Launch -WarnIfFinalElapsedMsExceeds 3000 -FailIfFinalElapsedMsExceeds 5000
```

## Package State And Logs

Resolve the registered dev package data root:

```powershell
$pkg = Get-AppxPackage -Name 'Stereo2Spatial.Dev'
$dataRoot = Join-Path $env:LOCALAPPDATA ("Packages\" + $pkg.PackageFamilyName)
$dataRoot
```

Important locations inside that root:

- `LocalState`
  durable app state
- `LocalState\logs`
  diagnostics session logs
- `Settings`
  package settings data
- `LocalState\models`
  managed model installs
- `LocalState\hrtfs`
  imported HRTF folders

The supported edit-build-run update path is to rebuild and rerun `RegisterDevPackage.ps1`. That flow is expected to preserve downloaded managed models across dev-package re-registration.

## Resetting Local Dev State

Close the app first:

```powershell
Get-Process -Name Stereo2Spatial -ErrorAction SilentlyContinue | Stop-Process -Force
```

Then remove the package state:

```powershell
$pkg = Get-AppxPackage -Name 'Stereo2Spatial.Dev'
$dataRoot = Join-Path $env:LOCALAPPDATA ("Packages\" + $pkg.PackageFamilyName)
$localState = Join-Path $dataRoot "LocalState"
$settings = Join-Path $dataRoot "Settings"
if (Test-Path -LiteralPath $localState) { Remove-Item -LiteralPath $localState -Recurse -Force }
if (Test-Path -LiteralPath $settings) { Remove-Item -LiteralPath $settings -Recurse -Force }
```

Removing `LocalState` also removes downloaded managed models, imported HRTFs, logs, and other packaged local state.

Re-register the package after clearing state:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\RegisterDevPackage.ps1 -ManifestPath .\Stereo2Spatial\x64\Release\AppxManifest.xml -Launch
```

## Unregistering The Dev Package

If you need to remove the loose-file dev package entirely:

```powershell
Get-AppxPackage -Name 'Stereo2Spatial.Dev' | Remove-AppxPackage
```

## Related Docs

- [Testing.md](./Testing.md)
- [ModelsAndAssets.md](./ModelsAndAssets.md)
- [Troubleshooting.md](./Troubleshooting.md)
- [ReleaseValidation.md](./ReleaseValidation.md)
