# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this is

Native OBS Studio plugin ("Facecam Zoom", id `facecam-zoom`) built on the official `obs-plugintemplate` scaffold. A GPU source filter that smoothly zooms a webcam source in/out on a hotkey toggle (no hard cut, configurable duration/easing), with optional face tracking (OpenCV YuNet, ONNX) that auto-centers the zoom on the detected face.

## Environment

Editing happens in WSL, but this is a **Windows-only, MSVC-built** plugin — it must stay binary-compatible with the user's installed OBS Studio (built with MSVC), so it cannot be cross-compiled with a Linux/GCC toolchain. The project intentionally lives under `C:\Streaming\Code\obs` (`/mnt/c/Streaming/Code/obs` from WSL) for that reason.

- Toolchain (already installed on the Windows host): Visual Studio 2022 Community with the C++ workload, which bundles its own CMake at:
  `C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe`
- vcpkg lives project-locally at `vcpkg/` (cloned + bootstrapped there, not a global install), used in manifest mode via `vcpkg.json` for OpenCV.
- Target OBS Studio install used for manual testing: `C:\Prog\obs-studio` (non-default path). Logs are at `%APPDATA%\obs-studio\logs\` even though this is otherwise a semi-portable install.
- All build/run commands must be invoked through WSL→Windows interop (`powershell.exe -Command "..."` from a WSL shell), since the toolchain, vcpkg, and OBS all live on the Windows side.

## Commands

All run from `C:\Streaming\Code\obs` via `powershell.exe -Command "cd 'C:\Streaming\Code\obs'; <cmd>"` from WSL.

Configure (also triggers vcpkg installing/building OpenCV on first run or on `vcpkg.json`/feature changes — can take many minutes; incremental reconfigures are fast):
```
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe' --preset windows-x64
```

Build:
```
& 'C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe' --build --preset windows-x64
```

Output: `build_x64/rundir/RelWithDebInfo/facecam-zoom.dll` (module) and `build_x64/rundir/RelWithDebInfo/facecam-zoom/` (data: locale, effect, model). vcpkg's post-build step auto-copies required OpenCV runtime DLLs next to `facecam-zoom.dll` in `build_x64/RelWithDebInfo/`.

**Deploy for manual testing** (OBS must be closed first — Windows locks the loaded DLL):
```powershell
Stop-Process -Name obs64 -Force -ErrorAction SilentlyContinue
```
then copy `facecam-zoom.dll` + the `opencv_*4.dll`/`libprotobuf.dll`/`abseil_dll.dll`/`z.dll` runtime DLLs from `build_x64/RelWithDebInfo/` into `C:\Prog\obs-studio\obs-plugins\64bit\`, and the `build_x64/rundir/RelWithDebInfo/facecam-zoom/` data folder into `C:\Prog\obs-studio\data\obs-plugins\facecam-zoom\`. Then relaunch `C:\Prog\obs-studio\bin\64bit\obs64.exe`.

There is no automated test suite; verification is done by launching OBS and checking `%APPDATA%\obs-studio\logs\<latest>.txt` for `[facecam-zoom] plugin loaded successfully`, then manually testing the filter/hotkey in the UI.

## Architecture

- `src/plugin-main.cpp` — module entry point, just calls `zoom_filter_register()`.
- `src/zoom-filter.h` / `.cpp` — the OBS source filter (`obs_source_info`, id `facecam_zoom_filter`, `OBS_SOURCE_TYPE_FILTER`). Owns the animation state machine, the GPU crop/zoom rendering, and periodic readback for face detection. All callbacks are file-local (anonymous namespace); only `zoom_filter_register()` is exported.
- `src/face-tracker.h` / `.cpp` — `FaceTracker` class wrapping `cv::FaceDetectorYN` (YuNet), running detection on its own background thread so inference never blocks the video/render thread. Frames are submitted by the filter (downscaled, BGRA); stale pending frames are dropped rather than queued. Smoothing (EMA) is applied inside the tracker.
- `data/zoom-crop.effect` — the actual crop/zoom GPU shader (HLSL via OBS's effect format). Takes `center` (normalized xy) and `half_size` (normalized crop half-extent) uniforms.
- `data/models/face_detection_yunet.onnx` — bundled YuNet model (fetched from `opencv/opencv_zoo`; note GitHub serves this as a Git-LFS pointer via `raw.githubusercontent.com` — use `media.githubusercontent.com` to get the actual binary).

Zoom levels are modeled as `ZoomStage` entries (`src/zoom-filter.h`): an `idle_stage` plus up to 8 configurable `stages`, each with its own zoom factor, center (fixed point or face-tracking), transition duration, and hotkey. `active_stage_index` (-1 = idle) tracks which one is current; a stage's hotkey toggles it on/off and switches directly between two active stages without passing through idle. Whenever the active stage changes, `current_zoom_factor` is snapshotted as `transition_start_zoom` and `transition_progress` resets to 0; `video_tick` advances that progress toward 1 at a rate derived from the *target* stage's own duration, applies `easing_in` or `easing_out` depending on whether the target zoom factor is above or below the snapshot, and lerps into `current_zoom_factor`. This is what makes interrupting mid-transition (including switching directly to a different active stage) reverse/redirect smoothly instead of needing a discrete state machine. Center resolution/smoothing is unchanged and independent of this — it always tracks whichever stage is currently active.

Face detection readback happens inside `video_render` (not `video_tick`, which has no active graphics context): every ~150ms it renders `obs_filter_get_target()` into a small downscaled `gs_texrender_t`, stages it to CPU via `gs_stagesurface_map`, and hands the copy to `FaceTracker::submit_frame()`. The actual crop/zoom draw uses `obs_source_process_filter_begin/end` with the plugin's own loaded effect.

### Non-obvious gotchas hit during development

- **vcpkg toolchain + template's dependency cache interact badly**: `cmake/common/buildspec_common.cmake`'s `_check_dependencies()` appends the downloaded OBS headers/libs (`.deps/`) to `CMAKE_PREFIX_PATH` as a `CACHE ... FORCE` from inside a `function()` scope. When the vcpkg toolchain file is active, it has already created a *normal* (non-cache) `CMAKE_PREFIX_PATH` variable at top-level scope, which shadows that cache update for the rest of the top-level `CMakeLists.txt`. Fix (already applied in `CMakeLists.txt`): explicitly `list(APPEND CMAKE_PREFIX_PATH "${CMAKE_CURRENT_SOURCE_DIR}/.deps")` again at top-level scope right before `find_package(libobs REQUIRED)`.
- **vcpkg's `opencv4` port has no `objdetect` feature** — `cv::FaceDetectorYN` lives in `objdetect`, which vcpkg auto-disables when `calib3d` isn't built. Enable it by requesting the `calib3d` feature in `vcpkg.json` (not `objdetect`, which doesn't exist as a feature name and will hard-error the manifest install).
- **`obs_hotkey_register_source()` silently no-ops on filters.** Filters are private `obs_source_t` objects (`source->context.private`), and that function refuses to register on private sources (returns `OBS_INVALID_HOTKEY_ID`, no error, no crash — the hotkey just never shows up in Settings → Hotkeys and never fires). Fix: register the hotkey on `obs_filter_get_parent(context)` instead of the filter's own context, done lazily on the first `video_tick` where the parent is non-null (the parent isn't attached yet during `create()`).
- Don't call `obs_source_update(source, settings)` from inside a filter's own `.create()` callback — `source->context.data` isn't assigned until after `create()` returns, so the update callback would run with a null `data` pointer. Call the filter's own update function directly on the freshly-created struct instead (see `zoom_filter_create()`).
- MSVC's `std::min`/`std::max` require both arguments to be the exact same type — mixing `float` and `double` fails template deduction with a confusing "no matching overloaded function" error pointing at the `initializer_list` overloads.
