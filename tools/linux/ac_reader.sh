#!/bin/bash
# On the Ubuntu VM, in its desktop: the demo in reader mode with Orca, whose debug log says what it speaks. Orca gets its own preferences folder,
# the sound is off meanwhile, and the desktop's accessibility switch is put back.      bash tools/linux/ac_reader.sh <run folder's name>
N=${1:-gmaccessibility}; O=~/run/$N.orca; rm -rf $O; mkdir -p $O/prefs
export XDG_RUNTIME_DIR=/run/user/$(id -u) DBUS_SESSION_BUS_ADDRESS=unix:path=/run/user/$(id -u)/bus DISPLAY=${DISPLAY:-:0}
[ -n "${XAUTHORITY:-}" ] || export XAUTHORITY=$(ls /run/user/$(id -u)/.mutter-Xwaylandauth.* /run/user/$(id -u)/gdm/Xauthority 2>/dev/null | head -1)
WAS=$(gsettings get org.gnome.desktop.interface toolkit-accessibility); MUTE=$(wpctl get-volume @DEFAULT_AUDIO_SINK@ | grep -c MUTED)
wpctl set-mute @DEFAULT_AUDIO_SINK@ 1
orca --replace --user-prefs-dir=$O/prefs --debug-file=$O/orca.log > $O/orca.out 2>&1 &
ORCA=$!
sleep 8
LXRUN_TIMEOUT=110 lxrun $N GMACCESSIBILITY_READER=1 > $O/game.txt 2>&1 &
GAME=$!
sleep 14
python3 "$(dirname "$0")/ac_tree.py" > $O/tree.txt 2>&1
wait $GAME
kill $ORCA; sleep 1
gsettings set org.gnome.desktop.interface toolkit-accessibility $WAS; [ "$MUTE" = 1 ] || wpctl set-mute @DEFAULT_AUDIO_SINK@ 0
echo "== the tree, as AT-SPI gives it, and the actions"; cat $O/tree.txt
echo "== the game"; cat ~/.config/GMAccessibility/gmaccessibility_reader_log.txt
echo "== what Orca speaks"; grep -aE "SPEECH OUTPUT|SPEECH: Speak" $O/orca.log | cut -c1-220 | head -80
