#!/usr/bin/env bash
set -euo pipefail

echo "=== MC ToneLab VST3/AU — macOS Universal Build (By Manuel Camargo) ==="

if ! command -v cmake >/dev/null 2>&1; then
  echo "Error: CMake no está instalado. Instálalo con: brew install cmake"
  exit 1
fi

cmake -B build -G Xcode \
  -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0

cmake --build build --config Release --parallel

VST3_SRC="build/MCToneLab_artefacts/Release/VST3/Don key Guitar Amp.vst3"
AU_SRC="build/MCToneLab_artefacts/Release/AU/Don key Guitar Amp.component"

mkdir -p "$HOME/Library/Audio/Plug-Ins/VST3" "$HOME/Library/Audio/Plug-Ins/Components"
cp -R "$VST3_SRC" "$HOME/Library/Audio/Plug-Ins/VST3/"
cp -R "$AU_SRC" "$HOME/Library/Audio/Plug-Ins/Components/"

echo "✅ Instalado en:"
echo "   - $HOME/Library/Audio/Plug-Ins/VST3/Don key Guitar Amp.vst3"
echo "   - $HOME/Library/Audio/Plug-Ins/Components/Don key Guitar Amp.component"
