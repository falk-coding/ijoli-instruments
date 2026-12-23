#!/bin/bash
# Installs KL-27 (Falk Instruments) – VST3 + AU – for the current user and removes the
# macOS quarantine flag so your DAW can load the plugin. No admin rights needed.
set -e
cd "$(dirname "$0")"

VST3_DIR="$HOME/Library/Audio/Plug-Ins/VST3"
AU_DIR="$HOME/Library/Audio/Plug-Ins/Components"
mkdir -p "$VST3_DIR" "$AU_DIR"

echo "Installing KL-27 …"
rm -rf "$VST3_DIR/KL-27.vst3" "$AU_DIR/KL-27.component"
cp -R KL-27.vst3 "$VST3_DIR/"
cp -R KL-27.component "$AU_DIR/"
xattr -dr com.apple.quarantine "$VST3_DIR/KL-27.vst3" "$AU_DIR/KL-27.component" 2>/dev/null || true

# Make macOS rescan Audio Units.
killall -9 AudioComponentRegistrar 2>/dev/null || true

echo ""
echo "Done!"
echo "  VST3: $VST3_DIR/KL-27.vst3"
echo "  AU:   $AU_DIR/KL-27.component"
echo ""
echo "Restart your DAW. KL-27 is under Instruments → Falk Instruments → KL-27."
echo "Logic/GarageBand use AU; others (Reason, Ableton, Cubase …) use VST3."
echo ""
read -n 1 -s -r -p "Press any key to close."
