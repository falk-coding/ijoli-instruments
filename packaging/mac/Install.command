#!/bin/bash
# Installs mdl4 (Falk Instruments) – VST3 + AU – for the current user and removes the
# macOS quarantine flag so your DAW can load the plugin. No admin rights needed.
set -e
cd "$(dirname "$0")"

VST3_DIR="$HOME/Library/Audio/Plug-Ins/VST3"
AU_DIR="$HOME/Library/Audio/Plug-Ins/Components"
mkdir -p "$VST3_DIR" "$AU_DIR"

echo "Installing mdl4 …"
rm -rf "$VST3_DIR/mdl4.vst3" "$AU_DIR/mdl4.component"
cp -R mdl4.vst3 "$VST3_DIR/"
cp -R mdl4.component "$AU_DIR/"
xattr -dr com.apple.quarantine "$VST3_DIR/mdl4.vst3" "$AU_DIR/mdl4.component" 2>/dev/null || true

# Make macOS rescan Audio Units.
killall -9 AudioComponentRegistrar 2>/dev/null || true

echo ""
echo "Done!"
echo "  VST3: $VST3_DIR/mdl4.vst3"
echo "  AU:   $AU_DIR/mdl4.component"
echo ""
echo "Restart your DAW. mdl4 is under Instruments → Falk Instruments → mdl4."
echo "Logic/GarageBand use AU; others (Reason, Ableton, Cubase …) use VST3."
echo ""
read -n 1 -s -r -p "Press any key to close."
