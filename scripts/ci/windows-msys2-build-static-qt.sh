#!/usr/bin/env bash
set -euo pipefail

project_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
root="${UTSURE_THIRD_PARTY_ROOT:-${project_root}/.deps}/qt-static"
version="${UTSURE_QT_VERSION:-6.12.1}"
series="${version%.*}"
prefix="${root}/prefix"
source="${root}/source"
archives="${root}/archives"
artifact="${UTSURE_ARTIFACT_ROOT:-${project_root}/artifacts}/static-qt-source"
jobs="${UTSURE_QT_BUILD_JOBS:-2}"
metadata="${root}/build-metadata"
mkdir -p "$source" "$archives" "$artifact" "$metadata"
prefix_win="$(cygpath -m "$prefix")"

# Build all Qt libraries with one version and the same UCRT64 compiler as Utsure.
# The encoder and preview decoder use the separately pinned media stack; Qt
# Multimedia only provides audio output and WAV notifications in this app.
# Qt Multimedia still compiles its built-in video shaders even with its FFmpeg
# backend disabled. Install ShaderTools (including qsb) before Multimedia.
for module in qtbase qtsvg qtshadertools qtmultimedia; do
  archive="${module}-everywhere-src-${version}.tar.xz"
  if [[ ! -f "${archives}/${archive}" ]]; then
    curl --fail --location --retry 3 --output "${archives}/${archive}.part" \
      "https://download.qt.io/official_releases/qt/${series}/${version}/submodules/${archive}"
    mv "${archives}/${archive}.part" "${archives}/${archive}"
  fi
  if [[ ! -f "${source}/${module}/CMakeLists.txt" ]]; then
    mkdir -p "${source}/${module}"
    tar -xJf "${archives}/${archive}" -C "${source}/${module}" --strip-components=1
  fi
  cp "${archives}/${archive}" "$artifact/"
done
(
  cd "$artifact"
  sha256sum ./*.tar.xz > qt-source-sha256.txt
)
git -C "$project_root" archive --format=tar.gz --prefix=utsure/ HEAD > "$artifact/utsure-source.tar.gz"
pacman -Q > "$artifact/msys2-package-versions.txt"
cp "$project_root/docs/dev/windows-static-qt.md" "$artifact/README.md"

# Only reuse an exact CI cache hit. Local builds still configure and compile,
# which is necessary when relinking against locally modified Qt sources.
if [[ "${UTSURE_QT_CACHE_HIT:-false}" == "true" ]]; then
  test -f "$metadata/complete" || { echo "Incomplete static Qt cache." >&2; exit 1; }
  test "$(cat "$metadata/complete")" = "$version"
  for module in Core Gui Widgets Svg ShaderTools Multimedia; do
    test -f "$prefix/lib/cmake/Qt6${module}/Qt6${module}Config.cmake" || {
      echo "Missing cached Qt module: $module" >&2
      exit 1
    }
  done
  for module in qtbase qtsvg qtshadertools qtmultimedia; do
    cp "$metadata/${module}-CMakeCache.txt" "$artifact/"
  done
  echo "Reusing cached static Qt $version: $prefix_win"
  exit 0
fi

rm -f "$metadata/complete"
common=(
  -G Ninja
  -DCMAKE_BUILD_TYPE=Release
  "-DCMAKE_INSTALL_PREFIX=${prefix_win}"
  -DBUILD_SHARED_LIBS=OFF
  -DQT_BUILD_TESTS=OFF
  -DQT_BUILD_EXAMPLES=OFF
  -DQT_BUILD_BENCHMARKS=OFF
)
for module in qtbase qtsvg qtshadertools qtmultimedia; do
  extra=()
  if [[ "$module" == qtbase ]]; then
    extra+=("-DCMAKE_PREFIX_PATH=$(cygpath -m "${MSYSTEM_PREFIX:-/ucrt64}")")
  else
    extra+=("-DCMAKE_PREFIX_PATH=${prefix_win};$(cygpath -m "${MSYSTEM_PREFIX:-/ucrt64}")" "-DQt6_DIR=${prefix_win}/lib/cmake/Qt6")
  fi
  if [[ "$module" == qtmultimedia ]]; then
    # Fail clearly rather than entering Multimedia without its shader macros.
    test -f "${prefix}/lib/cmake/Qt6ShaderTools/Qt6ShaderToolsConfig.cmake" || {
      echo "Qt ShaderTools was not installed in the static Qt prefix." >&2
      exit 1
    }
    # No additional FFmpeg backend needed for QAudioSink and QSoundEffect.
    extra+=(-DFEATURE_ffmpeg=OFF -DFEATURE_native_windows_backend=ON)
  fi
  cmake -S "${source}/${module}" -B "${root}/build-${module}" "${common[@]}" "${extra[@]}"
  cmake --build "${root}/build-${module}" --parallel "$jobs"
  cmake --install "${root}/build-${module}"
  cp "${root}/build-${module}/CMakeCache.txt" "$metadata/${module}-CMakeCache.txt"
  cp "$metadata/${module}-CMakeCache.txt" "$artifact/"
done

printf "%s\n" "$version" > "$metadata/complete"
echo "Static Qt prefix: $prefix_win"
