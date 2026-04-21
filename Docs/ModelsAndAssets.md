# Models And Assets

This guide explains how Stereo2Spatial handles model bundles, HRTF assets, and generated outputs in local development and release validation.

## Overview

Stereo2Spatial separates three asset classes:

- model bundles
  local inference weights and runtime config used for spatial generation
- HRTF assets
  binaural rendering assets used when writing binaural output
- generated artifacts
  spatial and binaural files written beside tracked library content

The repository does not ship the production model bundle itself. Contributors must either download the recommended managed bundle through the app or point the app and validation scripts at a compatible local bundle directory. (Model located here: https://huggingface.co/francislabounty/stereo2spatial-v1)

## Model Sources

Stereo2Spatial supports two model-source patterns:

- managed recommended model install
  the app can download the approved recommended bundle from Hugging Face into packaged local state
- external local model bundle
  the app can use a validated bundle folder that already exists elsewhere on disk

In the packaged shell, these entry points are exposed from the Generation settings card:

- `Download model`
- `Choose local model`
- `Choose HRTF folder`

Managed installs live under the packaged app state root:

- `LocalState\models`

External local bundles stay in their original location. The app validates them before use but does not copy them into package state.
For normal local development, rebuilding and rerunning `RegisterDevPackage.ps1` is the supported update flow and is expected to preserve downloaded managed model installs across dev-package re-registration.

## Required Model Bundle Structure

A valid model bundle directory must contain these required files:

```text
<bundle-root>\
  config.json
  model.safetensors
  vae\
    ear_vae_v2.json
    ear_vae_v2_48k.pyt
```

Bundle validation classifies the bundle as:

- `Validated`
  structure and runtime config loaded successfully
- `Incomplete`
  the folder is missing or required files are missing
- `Invalid`
  files exist, but the runtime contract or config is unusable

Important nuance:

- structural validation is not the same as a full real-generation hardware qualification
- use the packaged real-generation validation lane when you need proof that the bundle works end to end on a qualified machine

## Recommended Managed Model Policy

Stereo2Spatial pins the approved recommended managed model through:

- [`Assets/ModelPolicy/RecommendedHuggingFaceBundlePolicy.json`](../Assets/ModelPolicy/RecommendedHuggingFaceBundlePolicy.json)

That policy currently pins:

- repository: `francislabounty/stereo2spatial-v1`
- immutable revision: `fe6683ab883474fabd38e83cbbdd6f72fbf5c903`

The policy records:

- the approved repository
- the pinned immutable revision
- the approved file allowlist
- the expected file sizes
- the expected SHA-256 digests

For managed recommended-model downloads, Stereo2Spatial verifies the downloaded bundle against that policy before finalizing the install. Unexpected files, file-size mismatches, digest mismatches, or revision mismatches are rejected.

Managed installs also include a bundle install manifest:

- `bundle-install-manifest.json`

That manifest records provenance and verified file metadata for the installed bundle.

## HRTF Assets

The repository includes a bundled default HRTF asset at:

- [`Assets/Hrtf/hrir_l2702_714/`](../Assets/hrtf/hrir_l2702_714)

That bundled asset includes:

- `metadata.json`
- `hrtf_bank.safetensors`

The default metadata currently describes:

- asset kind: `stereo2spatial_hrtf_bank`
- asset id: `hrir_l2702_714`
- sample rate: `48000`
- channel layout: `7.1.4`
- tensor file: `hrtf_bank.safetensors`

Imported custom HRTF folders are copied into packaged local state under:

- `LocalState\hrtfs`

An HRTF folder must contain the required metadata and tensor assets. Invalid or incomplete HRTF folders are rejected during import.

## Generated Output Locations

Stereo2Spatial keeps generated artifacts beside the tracked source library.

For a tracked library root, generated artifacts live under:

```text
<library-root>\.stereo2spatial\<session-or-track-folder>\
  spatial_714.wav
  binaural.wav
```

This boundary is intentional:

- generated outputs stay tied to the owning library root
- output roots must remain under the managed `.stereo2spatial` sidecar directory
- output roots must remain outside the installed model bundle directory

## Package-State Asset Locations

For the registered packaged app, the main local asset locations are:

- `LocalState\models`
  managed model installs
- `LocalState\hrtfs`
  imported HRTF folders
- `LocalState\logs`
  diagnostics logs

Use the commands in [LocalDevelopment.md](./LocalDevelopment.md) to resolve the actual package-family-specific state root on your machine.

## Real Generation Validation

To validate a real local model bundle through the packaged app:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\RunManualGPUGenerationValidation.ps1 -ModelBundlePath 'E:\path\to\model'
```

Or run the same lane through the release gate:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\RunReleaseGate.ps1 -RealGenerationModelBundlePath 'E:\path\to\model'
```

Use this when:

- qualifying a new model bundle on a real GPU machine
- validating generation-sensitive release changes
- proving end-to-end packaged generation before final signoff

## Related Docs

- [LocalDevelopment.md](./LocalDevelopment.md)
- [Testing.md](./Testing.md)
- [Troubleshooting.md](./Troubleshooting.md)
- [ReleaseValidation.md](./ReleaseValidation.md)
