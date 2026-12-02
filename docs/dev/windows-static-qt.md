# Experimental Windows static Qt build (M58)

Utsure remains a Qt Widgets app. This experiment links Qt Core, GUI, Widgets, SVG (build-time icon tool) and Multimedia statically from Qt 6.12.1 source, retaining the existing shared FFmpeg/Mangetsu/FFMS2 and other runtime dependencies. It is **not** an all-static or single-file portable package. Qt Multimedia uses its native Windows backend rather than building a second FFmpeg backend; Utsure's existing media processing continues to use its pinned FFmpeg stack. Interactive preview audio and notification playback must be verified on a real Windows desktop.

Qt Shader Tools is built before Multimedia to supply its shader-baking CMake functions and `qsb` host tool. It does not introduce Qt Quick or QML.

## Build and relink

Use the UCRT64 MSYS2 environment and the same dependency build steps and version pins in `.github/workflows/windows-msys2.yml`. The CI artifact named `utsure-static-qt-corresponding-source` in the same workflow run contains the four exact Qt source archives (Qt Base, SVG, Shader Tools and Multimedia), their SHA-256 manifest, Utsure's source at the build commit, Qt CMake configuration caches, and the MSYS2 package list. For rebuilding with modified Qt, extract the supplied archives under `.deps/qt-static/source/{qtbase,qtsvg,qtshadertools,qtmultimedia}` (strip the archive's top-level directory), modify the sources, and run the following from the Utsure source tree in UCRT64 Bash after preparing the dependencies:

```sh
export UTSURE_QT_VERSION=6.12.1
export UTSURE_STATIC_QT=ON
# Copy the original Qt source archives to .deps/qt-static/archives/ first.
bash scripts/ci/windows-msys2-build-static-qt.sh
export UTSURE_QT_PREFIX="$PWD/.deps/qt-static/prefix"
export UTSURE_QT_SOURCE_ROOT="$PWD/.deps/qt-static/source"
bash scripts/ci/windows-msys2-build.sh
bash scripts/ci/windows-msys2-package-portable.sh
```

When rebuilding Qt after modifications, delete its build directories and prefix first, and use a fresh Utsure build directory. This repository does not restrict running a modified/relinked executable. Qt is used under LGPL v3; the Utsure project license is unchanged. Preserve Qt and third-party notices. The source artifact is a CI validation aid, not a substitute for durable corresponding-source distribution with public binaries. Before publishing a release, provide the exact corresponding source and necessary build materials for all applicable dependencies, verify their licenses (including the GPL-enabled FFmpeg build), and keep the source available as required by those licenses. The experimental artifact must not be treated as a completed license audit.

## CI caching

The Windows workflow caches the installed static Qt prefix, original source archives, and Qt configuration metadata only after the full static Qt build completes. Its exact key includes Qt version, architecture, installed MSYS2 package versions, compiler/CMake versions, workspace paths, and the Qt build script hash. On a hit, the script validates the installation and recreates the source artifact with the current Utsure commit. It still extracts the Qt source archives for license files and source references. No intermediate object files or Utsure build output are cached. A cache miss requires a fresh Qt build; local modified-source rebuilds do not opt in to the CI cache.

## Verification

CMake rejects non-static Qt targets, packaging rejects Qt DLL imports and any Qt6 DLL in the portable tree, the existing offscreen and native smoke checks run, and the startup profiler reports static/shared linkage. Compare the static variant against the exact master base using the existing paired benchmark workflow. Qt's source build and the MSYS2 shared Qt baseline may have different feature configurations or patch versions; record both and do not attribute every difference solely to static linkage. Use reboot-controlled client testing for cold startup. Check preview audio and notification WAV playback manually. No startup improvement is claimed before measured results.
