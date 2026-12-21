# ZoomSync for OBS Studio

A GPU filter for OBS Studio that **smoothly zooms a source in and out on a hotkey** —
no hard cut. Configurable zoom factor, transition duration and easing, up to 8 zoom
stages, and (premium) automatic face tracking that keeps the zoom centred on your
face.

Made by [Aaronius](https://aaronius.com). Not affiliated with or endorsed by the
OBS Project.

---

## Install

1. Close OBS Studio.
2. Run the installer:
   - **`zoomsync-*-windows-x64-setup.exe`** — full version (with face tracking).
   - **`zoomsync-free-*-windows-x64-setup.exe`** — free version (no face tracking).
   Install **only one** of the two.
3. The installer puts the plugin into `%ProgramData%\obs-studio\plugins\<name>\`
   (OBS 34+ no longer loads plugins from the program folder) and removes an old copy
   from there. For a portable OBS install, pick the OBS folder manually when asked
   (the one containing `bin\`, `obs-plugins\`, `data\`).
4. Start OBS. Confirm it loaded: **Help → Log Files → View Current Log**, search
   for `zoomsync`.

Windows may show a SmartScreen warning ("unknown publisher") — the build is not
code-signed yet. Choose *More info → Run anyway*.

## Quick start

1. Right-click your webcam source → **Filters**.
2. Add an **Effect Filter → ZoomSync**.
3. In the filter settings:
   - Set **Number of Zoom Stages** and open each **Stage** group.
   - Per stage: **Zoom Factor**, **Transition Duration**, and a centre — either a
     fixed **Zoom Center X/Y**, or **Enable Face Tracking** (premium).
4. Open **Settings → Hotkeys**, search for **ZoomSync**, and bind a key to
   **Toggle Zoom Stage 1** (and more stages if you use them).
5. While streaming/recording, tap the key to zoom into that stage; tap again to
   return to Idle. Tapping a *different* stage's key switches straight to it.

### Idle zoom (hold to adjust)

**Idle** is the resting state. Two extra hotkeys — **Idle Zoom: Increase (hold)**
and **Idle Zoom: Decrease (hold)** — ramp the Idle zoom between 1.0× and 5.0×
while held. The value is saved with the scene.

### Easing

**Easing (Zoom In)** / **Easing (Zoom Out)** choose the acceleration curve. The
right one is applied automatically per transition depending on whether you are
zooming in or out.

## Free vs. premium

| | Free | Premium |
|---|---|---|
| Smooth hotkey zoom, up to 8 stages, easing, idle hold-adjust | ✅ | ✅ |
| Automatic face tracking (auto-centre on face) | — | ✅ |

## Feedback / bugs

Please report issues at
<https://github.com/aaroniusdersiebte/ZoomSync/issues> and attach your OBS
log (**Help → Log Files → Upload Current Log**).

## License

ZoomSync is licensed under **GPL v2.0 or later** (see [`LICENSE`](LICENSE)).
Complete corresponding source is in this repository. Third-party components and
their licenses are listed in [`THIRD_PARTY_LICENSES.md`](THIRD_PARTY_LICENSES.md).

## Building from source

Windows-only, MSVC. See [`CLAUDE.md`](CLAUDE.md) for the full toolchain and
commands. In short (from the repo root, Visual Studio 2022 + a bootstrapped
`vcpkg/`):

```powershell
cmake --preset windows-x64        # premium
cmake --build --preset windows-x64

cmake --preset windows-x64-free   # free
cmake --build --preset windows-x64-free
```

Installers are built from `installer/windows/*.iss` with Inno Setup:

```powershell
iscc /DMyAppVersion=1.0.0 installer\windows\zoomsync.iss
iscc /DMyAppVersion=1.0.0 installer\windows\zoomsync-free.iss
```
