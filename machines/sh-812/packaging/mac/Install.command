#!/bin/bash
# Installs SH-812 (Falk Instruments) – VST3 + AU – for the current user and removes the
# macOS quarantine flag so your DAW can load the plugin. No admin rights needed.
set -e
cd "$(dirname "$0")"

VST3_DIR="$HOME/Library/Audio/Plug-Ins/VST3"
AU_DIR="$HOME/Library/Audio/Plug-Ins/Components"
mkdir -p "$VST3_DIR" "$AU_DIR"

echo "Installing SH-812 …"
rm -rf "$VST3_DIR/SH-812.vst3" "$AU_DIR/SH-812.component"
cp -R SH-812.vst3 "$VST3_DIR/"
cp -R SH-812.component "$AU_DIR/"
xattr -dr com.apple.quarantine "$VST3_DIR/SH-812.vst3" "$AU_DIR/SH-812.component" 2>/dev/null || true

# Make macOS rescan Audio Units.
killall -9 AudioComponentRegistrar 2>/dev/null || true

echo ""
echo "Done!"
echo "  VST3: $VST3_DIR/SH-812.vst3"
echo "  AU:   $AU_DIR/SH-812.component"
echo ""
echo "Restart your DAW. SH-812 is under Instruments → Falk Instruments → SH-812."
echo "Logic/GarageBand use AU; others (Reason, Ableton, Cubase …) use VST3."
echo ""
read -n 1 -s -r -p "Press any key to close."
