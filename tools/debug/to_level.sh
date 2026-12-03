#!/bin/bash
# tools/debug/to_level.sh <name> [secs riding] - start the game, drive it with a
# live pad file to The Bronx (Hardcore Tour, first rider), ride forward, and
# capture the window to shots/<name>. Extra RECOMP_* variables pass through.
# Kills the run by PID at the end.
cd "$(dirname "$0")/../.."
N=$1; RIDE=${2:-15}
PAD=logs/$N.pad; LOG=logs/$N.log
: > $PAD
RECOMP_PAD_LIVE=$PAD RECOMP_WATCHDOG_SECS=0 ./build/Release/bmx_after_dark.exe > $LOG 2>&1 &
PID=$!
for i in $(seq 1 200); do grep -q "SFXMEN00" $LOG 2>/dev/null && break; sleep 1; done
sleep 12
for s in "start:200" "a:200" "a:200" "a:200"; do echo "$s" >> $PAD; sleep 6; done
sleep 50; echo "a:200" >> $PAD; sleep 6; echo "a:200" >> $PAD; sleep 8
(for k in $(seq 1 $(( (RIDE + 1) / 2 + 1 ))); do echo "lup+x:1500"; done) >> $PAD
mkdir -p shots/$N; rm -f shots/$N/*.png
python tools/debug/grab.py shots/$N 3 $RIDE >/dev/null 2>&1
python tools/debug/sheet.py shots/$N shots/$N.png 0 | tail -1
taskkill //F //PID $(tasklist //FI "IMAGENAME eq bmx_after_dark.exe" //FO CSV //NH | cut -d'"' -f4) >/dev/null 2>&1
wait $PID 2>/dev/null
grep -E "CRASH|Failed to resolve" $LOG | cut -c1-60 | sort | uniq -c | head
