#!/usr/bin/env bash
set -euo pipefail

echo "=== Don - Key Auto Limit — macOS Universal (arm64 + x86_64) Build ==="

if ! command -v cmake >/dev/null 2>&1; then
  echo "Error: cmake no está instalado. Instálalo con: brew install cmake"
  exit 1
fi

if ! xcode-select -p >/dev/null 2>&1; then
  echo "Error: Xcode Command Line Tools no detectadas. Ejecuta: xcode-select --install"
  exit 1
fi

cmake -B build \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" \
  -DCMAKE_OSX_DEPLOYMENT_TARGET="11.0"

cmake --build build --config Release --parallel

echo "=== Ejecutando pruebas unitarias DSP ==="
ctest --test-dir build --output-on-failure -C Release

VST3_PATH="build/DonKeyAutoLimit_artefacts/Release/VST3/Don - Key Auto Limit.vst3"
AU_PATH="build/DonKeyAutoLimit_artefacts/Release/AU/Don - Key Auto Limit.component"

echo ""
echo "Compilación exitosa:"
echo "  VST3: $VST3_PATH"
echo "  AU:   $AU_PATH"
echo ""

if [[ "${1:-}" == "--install" ]]; then
  mkdir -p "$HOME/Library/Audio/Plug-Ins/VST3" "$HOME/Library/Audio/Plug-Ins/Components"
  rm -rf "$HOME/Library/Audio/Plug-Ins/VST3/Don - Key Auto Limit.vst3"
  rm -rf "$HOME/Library/Audio/Plug-Ins/Components/Don - Key Auto Limit.component"
  cp -R "$VST3_PATH" "$HOME/Library/Audio/Plug-Ins/VST3/"
  cp -R "$AU_PATH" "$HOME/Library/Audio/Plug-Ins/Components/"
  xattr -cr "$HOME/Library/Audio/Plug-Ins/VST3/Don - Key Auto Limit.vst3"
  xattr -cr "$HOME/Library/Audio/Plug-Ins/Components/Don - Key Auto Limit.component"
  echo "Instalado en ~/Library/Audio/Plug-Ins/VST3 y Components."
fi
