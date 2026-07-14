# Stereo2Spatial Architecture

This contributor guide explains the app's runtime design, process boundaries,
and ownership rules.

## Goals

- Keep the packaged WinUI shell responsive during heavy media and model work.
- Keep generation, playback, model management, artifacts, and diagnostics local to the device.
- Contain the crash and hang blast radius of generation and playback execution.
- Keep state ownership explicit so the shell remains testable and debuggable.

## Runtime Topology

Stereo2Spatial ships as a packaged WinUI 3 desktop app with three local execution modes:

1. Shell process
   - owns UI, bindings, settings, queue/history, persistence, selection state, recovery, and projection
2. Generation worker mode
   - runs heavy generation work behind a brokered shell client
3. Playback worker mode
   - runs heavy playback work behind a brokered shell client

The worker modes are launched from the packaged binary and remain local-only.
Normal operation does not depend on a remote backend, service, or helper installed
outside the package. Network access is used only to download models from Hugging
Face when requested.

## Shell View And Controller Boundaries

- Models and projection/read-access types own durable shell state, catalog/configuration snapshots, and simple bindable data. They should remain free of direct XAML control access, navigation decisions, and worker launching logic.
- Views are the XAML surfaces plus minimal code-behind needed for layout, focus, composition, and control wiring. They should not own business rules, persistence, file-system mutation, queue/history mutation, or generation/playback orchestration.
- The controller layer in this repo is expressed through `*Host`, `*Presenter`, `*Commands`, `*Workflow`, and interaction/runtime factory types rather than a single `*Controller` suffix. Those types translate user intent into shell mutations, compose command contexts, coordinate async work, and publish updated projection state back to the views.
- Heavy generation and playback execution still belong in workers, not in shell
  UI orchestration code. Shell controllers may broker generation and playback
  requests, but they must not embed inference loops, playback loops, or other
  failure-prone execution directly in the UI process.

## Boundary Contracts

- Worker protocol payloads and SQLite rows may serialize string tokens for transport and storage compatibility, but shell/runtime code should use canonical domain types plus boundary parse/format helpers instead of free-string comparisons.
- Legacy persisted aliases should be normalized once at the storage or protocol boundary, not reinterpreted ad hoc throughout projection, orchestration, or UI-facing logic.
- When adding a new status, backend id, session kind, comparison route, or worker message type, update the canonical definition, boundary converters, and tests together.

## Contributor Guardrails

- Add new UI behavior by extending the existing host/presenter/command/workflow path instead of placing feature logic in XAML code-behind.
- Add new bindable state through projection/read-access/model types before wiring it into a view.
- Keep persistence, recovery, selection, and queue/history mutation in shell orchestration code so state ownership remains explicit and testable.
- Keep command and runtime contexts use-case scoped. Do not grow them into grab bags of nearby dependencies when a narrower workflow surface would keep ownership clearer.
- Keep naming aligned with the existing shell patterns. If a new type is acting as controller-layer orchestration, prefer the established `Host`, `Presenter`, `Commands`, or `Workflow` naming instead of introducing a parallel architectural vocabulary.

## Shell Responsibilities

The packaged shell is the source of truth for:

- windowing and WinUI interaction
- durable state and projection
- library indexing, queue/history persistence, and startup recovery
- local model and HRTF inventory presentation
- user-initiated generation and playback orchestration
- diagnostics collection and export

The shell does not directly perform the heavy generation or playback execution that can destabilize the UI process.

## Generation Worker Responsibilities

The generation worker owns execution-time generation concerns:

- model residency and reuse between generations
- Media Foundation decode used by the generation path
- LibTorch/CUDA inference
- progress, cancellation, and completion/failure signaling
- writing generation artifacts before the shell publishes the resulting state

This isolates the highest-risk GPU and inference work from the shell.

### Model and inference boundary

The worker loads the architecture declared by the selected bundle:

- `waveform` runs the V2 waveform-patch SpatialDiT without an EAR-VAE.
- `legacy_vae` runs the checkpoint-compatible V1 SpatialDiT and its bundled
  EAR-VAE.

Both models expose a clean-endpoint prediction to the shared sampler. The V1
adapter converts its historical velocity head at the model boundary, so windowing,
memory, noise, and solvers are not duplicated by architecture.

Timestep-major is the default long-audio schedule. Each solver field evaluation
sweeps every fixed-size window from left to right at one shared timestep, carries
memory only within that sweep, overlap-adds one song-level field, and then advances
the solver. Window-major remains an explicit comparison mode. Short inputs and the
last tail window are zero-padded to the training window size, and one seeded
song-level noise tensor supplies every overlapping window.

Output routing is part of the bundle contract. Direct-binaural two-channel models
write `binaural.wav` without HRTF processing. Speaker-layout models write the
layout artifact and may run the separate HRTF renderer.

## Playback Worker Responsibilities

The playback worker owns playback runtime concerns:

- decode and playback session setup
- playback transport execution and callbacks
- progress and terminal state signaling
- fault isolation for playback and device-facing playback code

The shell remains responsible for the UI-facing transport state and any projection updates that depend on playback callbacks.

## Persistence And Artifacts

- Library and queue/history persistence live in the shell-side databases.
- Recommended managed model installs remain app-managed.
- External local model folders remain external and are validated at selection/load/use boundaries.
- Generated artifacts remain beside the source library under `.stereo2spatial`.
- Diagnostics remain local by default.

## Production Invariants

- No cloud processing path is required for normal product operation.
- No duplicate worker-runtime tree should be reintroduced.
- No direct in-process generation or playback path should be introduced into shell UI code.
- The shell owns durable state; workers own execution.
- Off-machine diagnostics must remain explicit opt-in.
- Microsoft Store remains the only production release channel.
