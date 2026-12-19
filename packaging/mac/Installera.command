#!/bin/bash
# Installerar modell4 (Falk Instruments) – VST3 + AU – för den inloggade användaren och tar bort
# macOS-karantänen så att DAW:en kan ladda pluginet. Ingen admin-behörighet behövs.
set -e
cd "$(dirname "$0")"

VST3_DIR="$HOME/Library/Audio/Plug-Ins/VST3"
AU_DIR="$HOME/Library/Audio/Plug-Ins/Components"
mkdir -p "$VST3_DIR" "$AU_DIR"

echo "Installerar modell4 …"
rm -rf "$VST3_DIR/modell4.vst3" "$AU_DIR/modell4.component"
cp -R modell4.vst3 "$VST3_DIR/"
cp -R modell4.component "$AU_DIR/"
xattr -dr com.apple.quarantine "$VST3_DIR/modell4.vst3" "$AU_DIR/modell4.component" 2>/dev/null || true

# Låt macOS läsa in AU-pluginet på nytt.
killall -9 AudioComponentRegistrar 2>/dev/null || true

echo ""
echo "Klart!"
echo "  VST3: $VST3_DIR/modell4.vst3"
echo "  AU:   $AU_DIR/modell4.component"
echo ""
echo "Starta om din DAW. modell4 finns under Instruments → Falk Instruments → modell4."
echo "Logic/GarageBand använder AU, övriga (Reason, Ableton, Cubase …) VST3."
echo ""
read -n 1 -s -r -p "Tryck på valfri tangent för att stänga."
