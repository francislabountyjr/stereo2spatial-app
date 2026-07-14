# Models And Assets

This guide explains how to choose and manage models and HRTF assets, where the
app writes generated audio, and how contributors can validate compatible model
bundles.

## Overview

Stereo2Spatial separates three asset classes:

- model bundles: local V1 or V2 inference weights and their versioned runtime
  contract
- HRTF assets: binaural rendering assets used only for speaker-layout model
  output
- generated artifacts: spatial and binaural files written beside tracked
  library content

The app does not include model weights in its installation. You can download an
approved model from the Generation settings or choose a compatible bundle that
is already on your PC.

## Model Sources

Stereo2Spatial supports two model-source patterns:

- managed catalog install: the app can download any available approved bundle
  from Hugging Face into packaged local state
- external local model bundle: the app can use a validated bundle folder that
  already exists elsewhere on disk

The Generation settings card shows each catalog model's version, output type,
and availability before download. It also provides:

- the model selector and `Download model`
- `Choose local model`
- `Choose HRTF folder` for speaker-layout models

Managed installs live under the packaged app state root:

- `LocalState\models`

External local bundles stay in their original location. The app validates them before use but does not copy them into package state.
For normal local development, rebuilding and rerunning `RegisterDevPackage.ps1` is the supported update flow and is expected to preserve downloaded managed model installs across dev-package re-registration.

## Model Architectures

Stereo2Spatial supports both bundle families through the same native inference
runtime and sampler implementations:

- V2 waveform
  - `architecture: waveform`
  - patches source waveform audio directly
  - does not contain or load an EAR-VAE
  - a two-channel target is `output_kind: direct_binaural`; it writes
    `binaural.wav` directly and does not use an HRTF
- V1 EAR-VAE
  - `architecture: legacy_vae`
  - preserves the historical latent model and velocity head
  - contains the matching 48 kHz EAR-VAE assets
  - the standard 12-channel model writes 7.1.4 before optional HRTF rendering

Both families use fixed training-size padded windows, a song-level noise field,
clean-prediction solver semantics, shared solver implementations, and
timestep-major inference by default. Window-major inference remains selectable
for comparison. Native CUDA generation uses FP32 by default to preserve quality
parity with the core inference path.

## Mix-Style Conditioning

Mix-style conditioning is optional and defaults to `No style`, which means the
app does not apply a sound style. Compatible V2 models expose
presets and normalized `0..1` controls in Generation settings. Moving any control
switches the selection to `Custom`.

The model bundle remains factual: it reports `architecture`, output facts,
`target_channels`, and `mix_style_dim`. It does not contain UI presets, control
labels, or a preset schema. The app owns those presentation choices and currently
recognizes these trained layouts:

- waveform, direct-binaural, two-channel output with `mix_style_dim: 10`
- waveform, 12-channel speaker output with `mix_style_dim: 13`

V1 models, models with `mix_style_dim: 0`, and unrecognized dimensions remain
unconditioned. A saved conditioned selection is retained when switching models,
but it is never sent to an unsupported model. The selected vector and its display
label are captured when a job enters the queue, so later settings changes cannot
alter already queued work.

The app-owned presets are Balanced, Front focus, Wide studio, Ambient wide,
Cinematic, Energetic motion, and Intimate. Controls omitted by a preset for the
full speaker layout use the neutral value `0.5`.

## Queue Generation Settings

The main `Queue` and `Regenerate` actions use the current defaults from Settings.
Their adjacent gear button stages per-action overrides for either one track or a
bulk selection. These overrides cover the sampler, step count, and optional
mix-style conditioning; they do not modify the global defaults.

`Model default` uses the sampler and step count exported with the selected model.
Explicit sampler choices are RES6S, Heun, Midpoint RK2, UniPC, and Euler, with a
step count from 1 through 256.

On the first gear-button use, the staged values come from the current Settings.
After a custom generation is confirmed, the next gear-button use restores those
last confirmed custom values. Canceling the dialog does not replace them. A
custom configuration can also be saved as an app-local named generation preset,
then reused or deleted from the same dialog.

Named generation presets and built-in mix-style choices belong to the app. Model
bundles contain only the runtime and capability facts needed to decide whether
mix-style controls apply; they never contain either kind of preset. When the
selected model does not expose a recognized conditioning layout, the dialog
offers unconditioned generation without mix-style controls.

Seed, timestep-major or window-major sampling order, device preference, and
artifact policy remain global Settings for both the main action and the gear
path. Queueing stores the staged sampler, steps, and conditioning together with
the queue-time seed, sampling order, and artifact decisions. Later Settings
edits, preset edits, or preset deletion cannot change that snapshot, and `Retry`
preserves it. Device preference remains global and is applied when execution is
dispatched rather than being stored by the per-action dialog.

## Required Model Bundle Structure

A valid V2 waveform bundle contains:

```text
<bundle-root>\
  config.json
  model.safetensors
```

A V1 EAR-VAE bundle additionally contains:

```text
<bundle-root>\
  config.json
  model.safetensors
  vae\
    ear_vae_v2.json
    ear_vae_v2_48k.pyt
```

The versioned `config.json` identifies the architecture, output kind, channel
layout/order, preprocessing, topology, and recommended inference settings. Old
unversioned V1 bundles remain supported through their latent-model fields.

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

## Managed Model Catalog and Policies

Stereo2Spatial discovers downloadable managed models through:

- [`Assets/ModelPolicy/ApprovedHuggingFaceModelCatalog.json`](../Assets/ModelPolicy/ApprovedHuggingFaceModelCatalog.json)
- [`Assets/ModelPolicy/RecommendedHuggingFaceBundlePolicy.json`](../Assets/ModelPolicy/RecommendedHuggingFaceBundlePolicy.json)

The catalog is the runtime source of truth. It records a stable model ID, display
name, architecture, output kind, availability, and the complete approved download
policy for each model. The single-model policy remains packaged for compatibility
with existing tooling and APIs.

The bundled catalog contains:

- Stereo2Spatial V2: recommended, `waveform`, direct-binaural output
- Stereo2Spatial V1: available for compatibility, `legacy_vae`, speaker-layout output

The entries pin:

- Stereo2Spatial V1
  - repository: `francislabounty/stereo2spatial-v1`
  - immutable revision: `fe6683ab883474fabd38e83cbbdd6f72fbf5c903`
- Stereo2Spatial V2
  - repository: `francislabounty/stereo2spatial-v2-binaural`
  - immutable revision: `3abccfcac141c1effd3e260e43cd8814ae864efc`

Each available entry records:

- the approved repository
- the pinned immutable revision
- the approved file allowlist
- the expected file sizes
- the expected SHA-256 digests

The `repo_id` field accepts either `owner/repository` or a full
`https://huggingface.co/owner/repository` URL; both normalize to the repository ID
used by the download client. Non-Hugging-Face URLs and repository subpaths are
rejected.

Publishing or revising a catalog entry requires the Hugging Face repository, the
same immutable requested/resolved commit, and every approved file's size and
SHA-256 digest. Available entries cannot use branch names, omit digests, use zero
sizes, or partially specify a policy.

For managed model downloads, Stereo2Spatial verifies the downloaded bundle against
the selected catalog entry before finalizing the install. Unexpected files, file-size
mismatches, digest mismatches, or revision mismatches are rejected.

Managed installs also include a bundle install manifest:

- `bundle-install-manifest.json`

That manifest records provenance and verified file metadata for the installed bundle.

## HRTF Assets

The repository includes a bundled default HRTF asset at:

- [`Assets/Hrtf/hrir_l2702_714/`](../Assets/Hrtf/hrir_l2702_714)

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

The files present depend on the selected model:

- V2 direct-binaural output writes only `binaural.wav`.
- V1 speaker-layout output writes `spatial_714.wav` and can also render
  `binaural.wav` through the selected HRTF. The spatial file can be retained or
  removed according to the artifact setting.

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

The packaged real-generation lane must use CUDA. To validate decoding and
generation with a specific audio file instead of the generated test signal, set
`STEREO2SPATIAL_REAL_INPUT_AUDIO` for the command:

```powershell
$env:STEREO2SPATIAL_REAL_INPUT_AUDIO = 'E:\path\to\input.wav'
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\RunManualGPUGenerationValidation.ps1 -ModelBundlePath 'E:\path\to\model'
Remove-Item Env:STEREO2SPATIAL_REAL_INPUT_AUDIO
```

For a compatible conditioned V2 bundle, the same packaged CUDA lane can select
and verify an app-owned preset:

```powershell
$env:STEREO2SPATIAL_REAL_MIX_STYLE_PRESET = 'balanced'
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\RunManualGPUGenerationValidation.ps1 -ModelBundlePath 'E:\path\to\model'
Remove-Item Env:STEREO2SPATIAL_REAL_MIX_STYLE_PRESET
```

## Related Docs

- [LocalDevelopment.md](./LocalDevelopment.md)
- [Testing.md](./Testing.md)
- [Troubleshooting.md](./Troubleshooting.md)
- [ReleaseValidation.md](./ReleaseValidation.md)
