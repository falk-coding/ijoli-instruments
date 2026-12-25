#!/bin/bash
# Bygger och testar en maskin på Linux: ci/linux.sh <maskin> [extra cmake-flaggor, t.ex. -DJUCE_DIR=...]
source "$(dirname "$0")/lib.sh" "$1"; shift
ci/check-name.sh
cmake -S "machines/$m" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release "$@"
cmake --build "$build" --parallel
out="$PWD/out/$m"; mkdir -p "$out"
case $m in
    ad-6)       (cd "$out"; xvfb-run -a "$OLDPWD/$build/Ad6Tests_artefacts/Release/Ad6Tests" --screenshot ad-6.png) ;;
    sh-812)     (cd "$out"; xvfb-run -a "$OLDPWD/$build/Sh812Tests_artefacts/Release/Sh812Tests" --screenshot sh-812.png) ;;
    mdl4|ls-40) "$build/EngineTest" --wav-dir "$out"
                s=$([ $m = mdl4 ] && echo Mdl4Shot || echo Ls40Shot); xvfb-run -a "$build/${s}_artefacts/Release/$s" --test
                xvfb-run -a "$build/${s}_artefacts/Release/$s" "$out/$m.png" 57 60 64 67 ;;
    *)          s="${target}Shot"; xvfb-run -a "$build/${s}_artefacts/Release/$s" --test
                xvfb-run -a "$build/${s}_artefacts/Release/$s" "$out/$m.png" ;;
esac
if [ -z "${PLUGINVAL:-}" ]; then
    curl -sSL -o pluginval.zip "$pluginval_url/pluginval_Linux.zip"; unzip -qo pluginval.zip; PLUGINVAL=./pluginval
fi
kor() { xvfb-run -a "$PLUGINVAL" --strictness-level 10 --validate-in-process --timeout-ms 600000 --validate "$art/VST3/$name.vst3" > "$out/pluginval.log" 2>&1; }
kod=0; kor || kod=$?
# pluginvals egen Linux-kod (JUCE RunLoop) kraschar ibland när pluginet stängs, ca 1 gång av 12 (utrett 2026-12-22).
# Bara just den kraschen (139) utan underkända tester får ett nytt försök. Testfel stoppar bygget direkt.
if [ "$kod" -eq 139 ] && ! grep -qE '^!!!|FAILED' "$out/pluginval.log"; then
    echo "::warning::pluginval kraschade (139) utan testfel, kör en gång till"; kod=0; kor || kod=$?
fi
tail -5 "$out/pluginval.log"
[ "$kod" -eq 0 ] || { grep -E '^!!!|FAILED' "$out/pluginval.log" || true; exit "$kod"; }
echo "$name $(version "$m"): alla tester och pluginval OK"
