#!/bin/bash
# Wii smoke test in dolphin-felk-riftwii.
#   DOLPHIN=/path/to/DolphinQt.app/Contents/MacOS/DolphinQt tests/dolphin/run.sh [boot.dol] [outdir]
# Any dolphin-felk-riftwii frontend that runs --script and can capture frames works.
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
: "${DOLPHIN:?set DOLPHIN to a dolphin-felk-riftwii DolphinQt}"
DOL=${1:-$ROOT/boot.dol}
OUT=${2:-$ROOT/test-out/wii}
WALL=${WALL:-600}
rm -rf "$OUT"
mkdir -p "$OUT/user/Config" "$OUT/sd/apps/babysmash"
cat >"$OUT/user/Config/Dolphin.ini" <<EOF
[Core]
SIDevice0 = 6
WiiSDCard = True
WiiSDCardAllowWrites = True
WiiSDCardEnableFolderSync = True
[General]
WiiSDCardPath = $OUT/sd.raw
WiiSDCardSyncFolder = $OUT/sd
[Interface]
UsePanicHandlers = False
ConfirmStop = False
[Analytics]
PermissionAsked = True
Enabled = False
EOF
printf '[Wiimote1]\nSource = 1\n[Wiimote2]\nSource = 0\n[Wiimote3]\nSource = 0\n[Wiimote4]\nSource = 0\n' >"$OUT/user/Config/WiimoteNew.ini"

BS_OUT="$OUT" "$DOLPHIN" -b -u "$OUT/user" -v Vulkan --script "$HERE/smoke.py" -e "$DOL" >"$OUT/dolphin.log" 2>&1 &
PID=$!
start=$(date +%s)
while kill -0 $PID 2>/dev/null; do
	grep -q DONE "$OUT/result.txt" 2>/dev/null && break
	# the game exits on its own after HOME: Dolphin keeps running, so stop once it has
	if grep -q HOLDING-HOME "$OUT/result.txt" 2>/dev/null; then sleep 20; break; fi
	[ $(($(date +%s) - start)) -ge "$WALL" ] && break
	sleep 2
done
kill $PID 2>/dev/null # lets Dolphin write the SD card back to the folder
sleep 8
kill -9 $PID 2>/dev/null

S="$OUT/sd/apps/babysmash"
if [ -f "$S/settings.cfg" ]; then echo "PASS settings.cfg saved"; else echo "FAIL settings.cfg missing"; fi >>"$OUT/result.txt"
if ls "$S"/saves/babysmash-*.png >/dev/null 2>&1; then echo "PASS screenshot saved"; else echo "FAIL no screenshot on SD"; fi >>"$OUT/result.txt"
# the script only gets to DONE if frames kept coming, i.e. HOME did not leave the game
if grep -q DONE "$OUT/result.txt"; then echo "FAIL HOME held did not exit"; else echo "PASS HOME held exits"; fi >>"$OUT/result.txt"
cat "$OUT/result.txt"
grep -q HOLDING-HOME "$OUT/result.txt" || { echo "FAIL script did not reach the end"; exit 1; }
! grep -q '^FAIL' "$OUT/result.txt"
