#!/bin/bash
# tools/debug/mode_test.sh <mode> [level-select rights] - load a level from the
# tour with the game mode forced (BAD_FORCE_MODE) and capture the loading card
# and the ride, to shots/mode<mode>.png.
cd "$(dirname "$0")/../.."
M=$1; R=${2:-0}; N=mode$M; PAD=logs/$N.pad; LOG=logs/$N.log; : > $PAD
BAD_FORCE_MODE=$M RECOMP_SKIP_INTROS=1 RECOMP_PAD_LIVE=$PAD RECOMP_WATCHDOG_SECS=0 \
  ./build/Release/bmx_after_dark.exe > $LOG 2>&1 &
for i in $(seq 1 90); do grep -q SFXMEN00 $LOG 2>/dev/null && break; sleep 1; done
sleep 6
for s in "start:200" "a:200" "a:200"; do echo "$s" >> $PAD; sleep 5; done
for k in $(seq 1 $R); do echo "right:150" >> $PAD; sleep 1.5; done
echo "${PICK:-a:200}" >> $PAD; sleep 8
mkdir -p shots/$N; python tools/debug/grab.py shots/$N 1 1 >/dev/null 2>&1
sleep 45; echo "a:200" >> $PAD; sleep 6; echo "a:200" >> $PAD; sleep 6
(for k in 1 2 3 4 5; do echo "lup+x:1500"; done) >> $PAD
python tools/debug/grab.py shots/$N 3 9 >/dev/null 2>&1
python tools/debug/sheet.py shots/$N shots/$N.png 0 >/dev/null
taskkill //F //IM bmx_after_dark.exe >/dev/null 2>&1
grep -a '\[BAD\] level start' $LOG | head -2
grep -aE 'CRASH|Failed to resolve' $LOG | head -3
