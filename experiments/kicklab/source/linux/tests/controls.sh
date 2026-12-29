#!/bin/sh
# SPDX-License-Identifier: AGPL-3.0-or-later
# Drives KICK with the hardware controls: records steps, plays them, saves a
# project from the display pages, starts a new one and opens the saved one.
set -eu
program=$1; kit=$2; work=$3
rm -rf "$work"; mkdir -p "$work/home"; cp -r "$kit" "$work/home/demo-kit"
cat > "$work/script" <<END
button step
pad 1 100
pad 1 0
pad 9 100
pad 9 0
button play
wait 1200
print
button stop
button browser
shot $work/displays.png
button tempo
knob 1 7
print
button file
turn 3
button push
wait 100
button soft4
wait 100
button file
button push
wait 100
print
button file
turn 1
button push
turn 60
button push
wait 100
print
quit
END
KICK_HOME="$work/home" KICK_AUDIO="raw:$work/sound.raw" timeout 40 "$program" --control "$work/script" > "$work/log"
cat "$work/log"
line(){ sed -n "$1p" "$work/log"; }
fail(){ echo "ECHEC : $1"; exit 1; }
tempo(){ line "$1" | sed 's/.*tempo=\([0-9.]*\).*/\1/'; }
line 1 | grep -q 'playing=1' || fail "le pattern ne joue pas"
[ "$(tempo 2)" != "$(tempo 1)" ] || fail "l'encodeur ne change pas le tempo"
ls "$work"/home/*.kicklab > /dev/null || fail "aucun projet enregistre"
[ "$(tempo 3)" != "$(tempo 2)" ] || fail "nouveau projet non cree"
[ "$(tempo 4)" = "$(tempo 2)" ] || fail "projet enregistre non rouvert"
[ -s "$work/displays.png" ] || fail "pas d'image des ecrans"
# A silent recording holds zero bytes only.
[ "$(tr -d '\000' < "$work/sound.raw" | wc -c)" -gt 1000 ] || fail "aucun son"
echo "PASS : commandes, ecrans, son et projets"
