#!/bin/bash
# The demo of `READER=1 tools/mac/ac_ios_build.sh` in our own iOS SIMULATOR with VoiceOver switched on inside it (never on a real device),
# then a change of text size, contrast and dark mode.       bash tools/mac/ac_ios_voiceover.sh [the same work folder]
set -u
WORK="${1:-/tmp/gmaccessibility_ios}"; OUT="$WORK/voiceover"; rm -rf "$OUT"; mkdir -p "$OUT"
BUNDLE=com.kaguva.gmaccessibility; APP="$WORK/dd/Build/Products/Release-iphonesimulator/GMAccessibility.app"
[ -d "$APP" ] || { echo "NO APP: $APP"; exit 1; }
lipo -info "$APP/GMAccessibility" | grep -q x86_64 && lipo -thin arm64 "$APP/GMAccessibility" -output "$APP/thin" && mv "$APP/thin" "$APP/GMAccessibility"
vtool -set-build-version 7 15.0 18.0 -replace -output "$APP/tmp" "$APP/GMAccessibility" 2>/dev/null && mv "$APP/tmp" "$APP/GMAccessibility"; codesign -f -s - --deep "$APP" 2>/dev/null
UDID=$(xcrun simctl list devices | grep " gmaccessibility_autotest_sim (" | head -1 | sed -E 's/.*\(([0-9A-F-]{36})\).*/\1/')
[ -n "$UDID" ] || { echo "run ac_ios_sim.sh first: it makes the simulator"; exit 1; }
S="xcrun simctl spawn $UDID"
xcrun simctl boot "$UDID" 2>/dev/null; xcrun simctl bootstatus "$UDID" -b >/dev/null 2>&1
xcrun simctl install "$UDID" "$APP"
$S defaults write com.apple.Accessibility VoiceOverTouchEnabled -bool true
$S defaults write com.apple.Accessibility VoiceOverTouchCaptionPanelEnabled -bool true
$S defaults write com.apple.VoiceOverTouch SCROCaptionPanelEnabled -bool true
$S notifyutil -p com.apple.accessibility.cache.vot 2>/dev/null
xcrun simctl shutdown "$UDID"; xcrun simctl boot "$UDID"; xcrun simctl bootstatus "$UDID" -b >/dev/null 2>&1
sleep 6
$S launchctl kickstart -p user/foreground/com.apple.VoiceOverTouch >/dev/null 2>&1; sleep 4
echo "VoiceOver process: $($S launchctl list 2>/dev/null | grep -i voiceover)"
xcrun -sdk iphonesimulator clang -arch arm64 -mios-simulator-version-min=15.0 -dynamiclib -fobjc-arc -framework UIKit -framework Foundation "$(dirname "$0")/voiceover_watch.m" -o "$WORK/watch.dylib" || exit 1
codesign -f -s - "$WORK/watch.dylib" 2>/dev/null
SIMCTL_CHILD_DYLD_INSERT_LIBRARIES="$WORK/watch.dylib" xcrun simctl launch --console-pty "$UDID" $BUNDLE > "$OUT/console.log" 2>&1 & LP=$!
for i in $(seq 1 60); do sleep 3; grep -q "AC: focus Volume" "$OUT/console.log" && [ ! -f "$OUT/shot.png" ] && xcrun simctl io "$UDID" screenshot "$OUT/shot.png" >/dev/null 2>&1; grep -q "AC: say" "$OUT/console.log" && break; done
xcrun simctl ui "$UDID" content_size accessibility-large; sleep 2; xcrun simctl ui "$UDID" increase_contrast enabled; sleep 2; xcrun simctl ui "$UDID" appearance dark; sleep 3
DATA=$(xcrun simctl get_app_container "$UDID" $BUNDLE data); find "$DATA" -name "gmaccessibility_reader_log.txt" -exec cp {} "$OUT/" \;
kill $LP 2>/dev/null
xcrun simctl ui "$UDID" content_size large; xcrun simctl ui "$UDID" increase_contrast disabled; xcrun simctl ui "$UDID" appearance light
$S defaults write com.apple.Accessibility VoiceOverTouchEnabled -bool false
xcrun simctl shutdown "$UDID"
echo "== the game and what VoiceOver did"; grep -aE "AC: |VO: " "$OUT/console.log" | sed -E 's/^[^ ]+ ([^ ]+) [^ ]+ /\1 /'
