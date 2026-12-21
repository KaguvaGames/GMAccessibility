#!/bin/bash
# Runs GMAccessibility on the Mac's Android emulator (never a real phone). Holds the emulator's lock the whole time.
#     bash tools/mac/ac_android_emu.sh <autotest apk, or - for none> [reader apk]
# 1. The autotest APK. 2. The demo APK in reader mode with tools/android/reader, a small screen reader that writes down what it gets; with TalkBack
# too when the emulator has it. What it changes in the emulator is put back. Output: ~/emu/gmaccessibility
set -u
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
export JAVA_HOME=~/tools/jdk17/Contents/Home ANDROID_HOME=~/Library/Android/sdk
export PATH=$JAVA_HOME/bin:$PATH
B=$ANDROID_HOME/build-tools/35.0.0; A="$ANDROID_HOME/platform-tools/adb -s emulator-5554"
PKG=com.kaguva.gmaccessibility; O=~/emu/gmaccessibility; rm -rf $O; mkdir -p $O
L=~/emu/.lock
for i in $(seq 1 240); do mkdir $L 2>/dev/null && break; P0=$(cat $L/pid 2>/dev/null); [ -n "$P0" ] && ! kill -0 $P0 2>/dev/null && rm -rf $L; sleep 5; done
[ -d $L ] && [ ! -f $L/pid ] && echo $$ > $L/pid; [ "$(cat $L/pid 2>/dev/null)" = $$ ] || { echo "emulator busy"; exit 9; }
trap 'rm -rf $L' EXIT
bash ~/tools/emu_start.sh </dev/null > $O/emu_start.out 2>&1 || { cat $O/emu_start.out; echo "emulator did not start"; exit 7; }
restore() {
    $A shell settings delete secure enabled_accessibility_services >/dev/null 2>&1; $A shell settings put secure accessibility_enabled 0 >/dev/null 2>&1
    $A uninstall $PKG >/dev/null 2>&1; $A uninstall com.kaguva.testreader >/dev/null 2>&1
    $A emu kill >/dev/null 2>&1; rm -rf $L
}
trap restore EXIT
ACT() { $B/aapt2 dump badging "$1" 2>/dev/null | sed -n "s/^launchable-activity: name='\([^']*\)'.*/\1/p" | head -1; }
echo "speech: $($A shell cmd package query-services -a android.intent.action.TTS_SERVICE 2>/dev/null | grep -m2 packageName | tr -d '\r\n ')  TalkBack: $($A shell pm list packages | grep -iE 'marvin|talkback' | tr -d '\r\n')"

run() { # apk, words that end it, seconds, log
    $A uninstall $PKG >/dev/null 2>&1; $A install -r -g "$1" 2>&1 | tail -1
    $A logcat -c; $A shell am start -W -n "$PKG/$(ACT "$1")" 2>&1 | grep -E 'Error'
    local E=$(( $(date +%s) + $3 ))
    while [ $(date +%s) -lt $E ]; do sleep 3; $A logcat -d > $O/$4.txt 2>/dev/null
        grep -aqE "$2" $O/$4.txt && break
        $A shell pidof $PKG >/dev/null || { echo "app gone"; break; }; done
    $A exec-out screencap -p > $O/$4.png; sleep 2; $A logcat -d > $O/$4.txt
    grep -aE 'FATAL|AndroidRuntime|UnsatisfiedLink|GMAccessibility:' $O/$4.txt | head -12
}
if [ "$1" != - ]; then
echo "== self-test"
run "$1" "AC: RESULT=" 400 autotest
grep -a "AC: " $O/autotest.txt | sed 's/.*AC: //' | awk '!seen[$0]++' | tail -45
fi

if [ -n "${2:-}" ]; then
    echo "== with a screen reader"
    W=$O/reader; mkdir -p $W/classes; S=$ROOT/tools/android/reader; J=$ANDROID_HOME/platforms/android-35/android.jar
    [ -f $J ] || J=$(ls -d $ANDROID_HOME/platforms/android-*/android.jar | tail -1)
    [ -f ~/.android/debug.keystore ] || keytool -genkeypair -keystore ~/.android/debug.keystore -storepass android -keypass android -alias androiddebugkey -dname "CN=Android Debug,O=Android,C=US" -keyalg RSA -validity 10000 2>/dev/null
    $B/aapt2 compile --dir $S/res -o $W/res.zip && $B/aapt2 link -o $W/raw.apk -I $J --manifest $S/AndroidManifest.xml $W/res.zip \
        && javac -source 11 -target 11 -Xlint:-options -cp $J -d $W/classes $S/ReaderService.java && $B/d8 --lib $J --min-api 26 --output $W $(find $W/classes -name "*.class") \
        && (cd $W && zip -q raw.apk classes.dex) && $B/zipalign -f 4 $W/raw.apk $W/reader.apk && $B/apksigner sign --ks ~/.android/debug.keystore --ks-pass pass:android $W/reader.apk || { echo "reader build failed"; exit 5; }
    $A install -r $W/reader.apk 2>&1 | tail -1
    for OP in BIND_ACCESSIBILITY_SERVICE ACCESS_RESTRICTED_SETTINGS; do $A shell appops set --uid com.kaguva.testreader $OP allow; $A shell appops set com.kaguva.testreader $OP allow; done
    $A shell settings put secure enabled_accessibility_services com.kaguva.testreader/.ReaderService
    $A shell settings put secure accessibility_enabled 1
    sleep 4; $A shell dumpsys accessibility | grep -iE "bound services|enabled services|crashed|touchExploration" | cut -c1-250
    run "$2" "AC: end" 100 reader
    grep -aE "TestReader|yoyo.*AC: " $O/reader.txt | sed -E 's/^[0-9-]+ ([0-9:.]+) +[0-9]+ +[0-9]+ [A-Z] /\1 /' > $O/reader_lines.txt; wc -l < $O/reader_lines.txt
    grep -avE "EVENT TYPE_WINDOW_CONTENT_CHANGED \[\] from android.view.SurfaceView|DemoGLSurfaceView' state" $O/reader_lines.txt | head -90

    echo "== with TalkBack"
    K=com.google.android.marvin.talkback
    if $A shell pm list packages | tr -d '\r' | grep -qx "package:$K"; then
        $A shell settings put secure enabled_accessibility_services '""'
        $A shell pm grant $K android.permission.POST_NOTIFICATIONS; $A shell pm grant $K android.permission.READ_PHONE_STATE # or it asks, over the game
        # its own log and its speech on the screen: only possible because the emulator's image allows root
        $A root >/dev/null; sleep 3; $A wait-for-device
        printf '<?xml version="1.0" encoding="utf-8" standalone="yes" ?>\n<map><string name="pref_log_level">2</string><boolean name="pref_tts_overlay" value="true" /><boolean name="first_time_user" value="false" /></map>\n' > $O/prefs.xml
        for D in /data/user_de/0/$K /data/data/$K; do
            $A shell "mkdir -p $D/shared_prefs; ls $D/shared_prefs"; $A push $O/prefs.xml $D/shared_prefs/${K}_preferences.xml >/dev/null
            $A shell "chown -R \$(stat -c %u:%g $D) $D/shared_prefs; restorecon -R $D/shared_prefs"; done
        $A shell settings put secure enabled_accessibility_services $K/$K.TalkBackService; $A shell settings put secure accessibility_enabled 1; sleep 6
        $A shell dumpsys accessibility | grep -iE "bound services|touchExploration" | cut -c1-250
        # as a player uses it: touch Music (TalkBack reads it), then double tap anywhere (TalkBack presses it)
        ( sleep 24; S=$($A shell wm size | grep -oE '[0-9]+x[0-9]+' | tail -1); H=${S%x*}; W=${S#*x}; X=$((W / 2 - H * 16 / 9 / 2 + H * 16 / 9 * 300 / 1280)); Y=$((H * 390 / 720)); echo "touch $X,$Y of ${W}x$H"
          $A shell "cmd input tap $X $Y"; sleep 2; $A shell "cmd input tap $X $Y & cmd input tap $X $Y" ) &
        ( for i in $(seq 1 22); do sleep 2; $A exec-out screencap -p > $O/tb_$i.png; done ) & 
        run "$2" "AC: end" 100 talkback
        sed -E 's/^[0-9-]+ ([0-9:.]+) +[0-9]+ +[0-9]+ [A-Z] /\1 /' $O/talkback.txt | grep -aiE "AC: |Speaking|speak\(|fragment|feedback" | grep -a "AC: \|talkback\|text=" | cut -c1-260 | head -70
        for G in POST_NOTIFICATIONS READ_PHONE_STATE; do $A shell pm revoke $K android.permission.$G; done
        $A shell "for D in /data/user_de/0/$K /data/data/$K; do rm -f \$D/shared_prefs/${K}_preferences.xml; done"
    fi
fi
echo "output: $O"
