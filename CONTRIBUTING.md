# Contributing to Stereo2Spatial

Thanks for contributing. This repository is a production-oriented Windows desktop application; changes should be scoped, testable, and aligned with the app's shipping architecture.

## Before You Start

- Use the issue templates for bugs, feature requests, and support questions.
- Open or reference an issue before starting significant feature work, architectural changes, or large refactors.
- Keep one logical change per pull request. Do not mix behavior changes, refactors, documentation rewrites, and tooling churn unless they are inseparable.
- Read [README.md](./README.md), [Docs/Architecture.md](./Docs/Architecture.md), [Docs/LocalDevelopment.md](./Docs/LocalDevelopment.md), [Docs/Testing.md](./Docs/Testing.md), [Docs/ModelsAndAssets.md](./Docs/ModelsAndAssets.md), [Docs/ReleaseValidation.md](./Docs/ReleaseValidation.md), [SECURITY.md](./SECURITY.md), and [SUPPORT.md](./SUPPORT.md) before proposing changes that affect those areas.

## Development Principles

- Keep the app WinUI 3 and Store-first.
- Preserve the shell/worker architecture: the packaged shell owns UI, durable state, settings, and projection; heavy generation and native playback execution stay brokered into worker modes.
- Do not introduce a duplicate native runtime tree, direct in-process generation, or playback execution from UI code.
- Keep diagnostics local by default.
- Prefer deterministic, scriptable build and validation flows.
- Update tests and documentation when behavior, architecture, validation flow, release mechanics, or support/security routing changes.

## Setup

1. Install the required Windows, Visual Studio, and WinUI/C++ workloads described in [README.md](./README.md).
2. Bootstrap vendored runtime dependencies:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\FetchRuntimeDeps.ps1
```

3. Build from a Visual Studio Developer PowerShell or equivalent environment with `msbuild` available:

```powershell
msbuild .\Stereo2Spatial\Stereo2Spatial.sln /restore /p:RestorePackagesConfig=true /p:Configuration=Release /p:Platform=x64
```

4. Register and launch the packaged dev app:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\RegisterDevPackage.ps1 -ManifestPath .\Stereo2Spatial\x64\Release\AppxManifest.xml -Launch
```

Use [Docs/LocalDevelopment.md](./Docs/LocalDevelopment.md) for the full local loop, package-state reset flow, and diagnostics locations.

## Validation Expectations

Run the narrowest validation that actually covers your change.

Pull requests automatically run text, formatting, PowerShell, dependency, and
secret checks that do not build the app. The full Windows validation and C++
CodeQL workflows are available as manual runs from GitHub Actions. Contributors
remain responsible for running the appropriate local build and test lanes and
reporting those results in the pull request.

- Documentation-only changes:
  - run the repo text-hygiene check or equivalent minimal validation used by the project
- Code changes with normal product impact:
  - run `RunCIGate.ps1`
- Changes affecting packaged shell behavior, playback, generation, packaging, or release mechanics:
  - run `RunCIGate.ps1`
  - run `RunReleaseGate.ps1`
- Changes affecting the real packaged GPU generation path, worker protocol, or final release signoff:
  - run the release gate
  - run the manual packaged GPU validation on a qualified machine when available

Repo-wide CI gate:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\RunCIGate.ps1
```

Local release gate:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\RunReleaseGate.ps1
```

Qualified-machine real packaged generation lane:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\Windows\RunManualGPUGenerationValidation.ps1 -ModelBundlePath 'E:\path\to\model'
```

If you cannot run a validation step that would normally be expected for your change, say that explicitly in the pull request and explain why.

For targeted local test commands, see [Docs/Testing.md](./Docs/Testing.md). For model and HRTF requirements, see [Docs/ModelsAndAssets.md](./Docs/ModelsAndAssets.md).

## Pull Request Expectations

- Fill out the pull request template completely.
- Link the related issue when one exists.
- Describe the user-visible or architecture-visible change, not just the file diff.
- Include validation results for the steps you actually ran.
- Include screenshots or recordings for user-facing UI changes when they materially help review.
- Keep follow-up work explicit instead of hiding known gaps.

## Coding And Review Guidelines

- Follow the repository `.editorconfig`.
- Keep WinUI and XAML changes aligned with platform performance fundamentals.
- Prefer small, testable native units and automation-friendly shell behavior.
- Do not introduce unrelated file churn, opportunistic renames, or broad layout changes in a focused pull request.
- Preserve clear ownership boundaries. If a change makes ownership less obvious, it is probably moving in the wrong direction.
- Keep domain contracts typed and boundary-owned. Do not introduce new free-string status, backend, session-kind, comparison-route, or worker-message values outside the canonical conversion layer.
- Keep command/runtime contexts use-case scoped. Do not grow workflow context structs into grab bags of nearby dependencies when a narrower surface or small runtime interface would keep ownership clearer.
- Add or update tests when behavior changes.
- Update public docs when contributor workflows, validation flows, support routing, security reporting, or release mechanics change.

## Local-Only Files And Generated Output

Do not commit local machine files, generated packaging artifacts, or local state, including:

- `Stereo2Spatial/Stereo2Spatial/Package.StoreAssociation.xml`
- `Stereo2Spatial/Stereo2Spatial/Packaging.Local.props`
- `.app_state/`
- `.artifacts/`
- build output under `Stereo2Spatial/x64/`, `AppPackages/`, `TestResults/`, and similar generated directories

## Security

Do not use public pull requests or issues to disclose undisclosed vulnerabilities. Follow [SECURITY.md](./SECURITY.md).

## Conduct

By participating in this repository, you agree to follow [CODE_OF_CONDUCT.md](./CODE_OF_CONDUCT.md).
