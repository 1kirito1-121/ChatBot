#!/usr/bin/env bash
set -euo pipefail

project_root="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
qt_root="${QT_MINGW_ROOT:-$HOME/.local/opt/chatbot-cross/qt6-mingw}"
build_dir="${project_root}/build-windows-mingw"
package_dir="${build_dir}/package"

if [[ ! -f "${qt_root}/lib/cmake/Qt6/Qt6Config.cmake" ]]; then
  printf 'Windows Qt kit not found: %s\n' "$qt_root" >&2
  printf 'Build/install Qt 6 qtbase for MinGW into QT_MINGW_ROOT first.\n' >&2
  exit 2
fi

cmake -S "$project_root" -B "$build_dir" \
  -DCMAKE_TOOLCHAIN_FILE="${project_root}/cmake/mingw-w64-toolchain.cmake" \
  -DCMAKE_PREFIX_PATH="$qt_root" \
  -DBUILD_TESTING=OFF \
  -DCMAKE_BUILD_TYPE=Release

cmake --build "$build_dir" --parallel "${JOBS:-2}"
cmake --install "$build_dir" --prefix "$package_dir"

mkdir -p "$package_dir/plugins"
if [[ -d "${qt_root}/bin" ]]; then
  find "${qt_root}/bin" -maxdepth 1 -type f -iname '*.dll' \
    -exec cp -f {} "$package_dir/" \;
fi
if [[ -d "${qt_root}/plugins" ]]; then
  cp -a "${qt_root}/plugins/." "$package_dir/plugins/"
fi

if [[ ! -f "${package_dir}/chat_bot.exe" ]]; then
  printf 'Windows executable was not installed to %s\n' "$package_dir" >&2
  exit 3
fi
if [[ ! -f "${package_dir}/Qt6Core.dll" ]]; then
  printf 'Qt6Core.dll is missing from the target Qt prefix: %s\n' "$qt_root" >&2
  exit 3
fi
if [[ ! -f "${package_dir}/plugins/platforms/qwindows.dll" ]]; then
  printf 'Qt Windows platform plugin qwindows.dll is missing from %s\n' "$qt_root" >&2
  exit 3
fi

for runtime_dll in libstdc++-6.dll libgcc_s_seh-1.dll libwinpthread-1.dll; do
  runtime_path="$(x86_64-w64-mingw32-g++ -print-file-name="$runtime_dll")"
  if [[ -f "$runtime_path" ]]; then
    cp -f "$runtime_path" "$package_dir/"
  fi
done

printf 'Windows package: %s/chat_bot.exe\n' "$package_dir"
printf 'Run it with Wine for a basic launch check, or copy the package to Windows.\n'