#!/bin/bash
# Installs Chord Quest (VST3 + AU) from the downloaded zip folder into your user plug-in folders.
# Double-click this file in Finder (or run it from Terminal).
set -e
cd "$(dirname "$0")"

VST3_DIR="$HOME/Library/Audio/Plug-Ins/VST3"
AU_DIR="$HOME/Library/Audio/Plug-Ins/Components"
mkdir -p "$VST3_DIR" "$AU_DIR"

rm -rf "$VST3_DIR/Chord Quest.vst3" "$AU_DIR/Chord Quest.component"
cp -R "Chord Quest.vst3" "$VST3_DIR/"
cp -R "Chord Quest.component" "$AU_DIR/"

# Downloaded files are quarantined by macOS: remove the flag so the DAW can load the plug-in.
xattr -dr com.apple.quarantine "$VST3_DIR/Chord Quest.vst3" "$AU_DIR/Chord Quest.component" 2>/dev/null || true
[ -d "Chord Quest.app" ] && xattr -dr com.apple.quarantine "Chord Quest.app" 2>/dev/null || true

# Refresh the Audio Unit cache
killall -9 AudioComponentRegistrar 2>/dev/null || true

echo ""
echo "Chord Quest installed:"
echo "  $VST3_DIR/Chord Quest.vst3"
echo "  $AU_DIR/Chord Quest.component"
echo ""
echo "In FL Studio: Options > Manage plugins > Find installed plugins, then load 'Chord Quest' as a generator."
