#!/bin/bash
# Build Chord Quest locally on a Mac and install it into ~/Library/Audio/Plug-Ins.
# Requirements: Xcode Command Line Tools (xcode-select --install) and CMake (brew install cmake).
set -e
cd "$(dirname "$0")/.."

command -v cmake >/dev/null || { echo "CMake is missing: brew install cmake"; exit 1; }
xcode-select -p >/dev/null 2>&1 || { echo "Xcode Command Line Tools missing: xcode-select --install"; exit 1; }

cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="$(uname -m)"
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure

ART="build/ChordQuest_artefacts/Release"
for b in "$ART/VST3/Chord Quest.vst3" "$ART/AU/Chord Quest.component" "$ART/Standalone/Chord Quest.app"; do
  codesign --force --deep --sign - "$b"
done

mkdir -p dist/local
rm -rf dist/local/*
cp -R "$ART/VST3/Chord Quest.vst3" "$ART/AU/Chord Quest.component" "$ART/Standalone/Chord Quest.app" dist/local/
cp scripts/install_mac.command dist/local/
bash dist/local/install_mac.command
