# OBS Plugin Template

## Introduction

The plugin template is meant to be used as a starting point for OBS Studio plugin development. It includes:

* Boilerplate plugin source code
* A CMake project file
* GitHub Actions workflows and repository actions

## Facecam Zoom

This repository is the "Facecam Zoom" OBS Studio filter: a GPU source filter
that smoothly zooms a webcam source in and out, with optional face tracking
to auto-center the zoom on the detected face.

### Zoom stages

Configure an **Idle** state plus up to 8 **zoom stages** in the filter's
Properties dialog (set "Number of Zoom Stages" to reveal more). Each stage
has its own zoom factor, transition duration, and center point — either a
fixed point or "Enable Face Tracking" to follow the detected face.

Each stage gets its own hotkey (bind them under Settings → Hotkeys as
"Toggle Zoom Stage 1", "Toggle Zoom Stage 2", ...). Pressing a stage's
hotkey while idle zooms into that stage; pressing it again returns to idle.
Pressing a *different* stage's hotkey while one is already active switches
directly to the new stage without passing back through idle.

Zoom-in and zoom-out transitions can use different easing curves
("Easing (Zoom In)" / "Easing (Zoom Out)"), each chosen per transition based
on whether the target zoom factor is above or below the stage you're
switching from.

### Hold-to-adjust Idle zoom

Two additional hotkeys — "Idle Zoom: Increase (hold)" and "Idle Zoom:
Decrease (hold)" — ramp the Idle zoom factor up/down for as long as they're
held, clamped between 1.0x and 5.0x. The adjusted value is saved back to the
filter's settings when the key is released, so it persists across restarts.

See `CLAUDE.md` for build/deploy instructions and architecture details.

## Supported Build Environments

| Platform  | Tool   |
|-----------|--------|
| Windows   | Visual Studio 17 2022 |
| macOS     | XCode 16.0 |
| Windows, macOS  | CMake 3.30.5 |
| Ubuntu 24.04 | CMake 3.28.3 |
| Ubuntu 24.04 | `ninja-build` |
| Ubuntu 24.04 | `pkg-config`
| Ubuntu 24.04 | `build-essential` |

## Quick Start

An absolute bare-bones [Quick Start Guide](https://github.com/obsproject/obs-plugintemplate/wiki/Quick-Start-Guide) is available in the wiki.

## Documentation

All documentation can be found in the [Plugin Template Wiki](https://github.com/obsproject/obs-plugintemplate/wiki).

Suggested reading to get up and running:

* [Getting started](https://github.com/obsproject/obs-plugintemplate/wiki/Getting-Started)
* [Build system requirements](https://github.com/obsproject/obs-plugintemplate/wiki/Build-System-Requirements)
* [Build system options](https://github.com/obsproject/obs-plugintemplate/wiki/CMake-Build-System-Options)

## GitHub Actions & CI

Default GitHub Actions workflows are available for the following repository actions:

* `push`: Run for commits or tags pushed to `master` or `main` branches.
* `pr-pull`: Run when a Pull Request has been pushed or synchronized.
* `dispatch`: Run when triggered by the workflow dispatch in GitHub's user interface.
* `build-project`: Builds the actual project and is triggered by other workflows.
* `check-format`: Checks CMake and plugin source code formatting and is triggered by other workflows.

The workflows make use of GitHub repository actions (contained in `.github/actions`) and build scripts (contained in `.github/scripts`) which are not needed for local development, but might need to be adjusted if additional/different steps are required to build the plugin.

### Retrieving build artifacts

Successful builds on GitHub Actions will produce build artifacts that can be downloaded for testing. These artifacts are commonly simple archives and will not contain package installers or installation programs.

### Building a Release

To create a release, an appropriately named tag needs to be pushed to the `main`/`master` branch using semantic versioning (e.g., `12.3.4`, `23.4.5-beta2`). A draft release will be created on the associated repository with generated installer packages or installation programs attached as release artifacts.

## Signing and Notarizing on macOS

Basic concepts of codesigning and notarization on macOS are explained in the correspodning [Wiki article](https://github.com/obsproject/obs-plugintemplate/wiki/Codesigning-On-macOS) which has a specific section for the [GitHub Actions setup](https://github.com/obsproject/obs-plugintemplate/wiki/Codesigning-On-macOS#setting-up-code-signing-for-github-actions).
