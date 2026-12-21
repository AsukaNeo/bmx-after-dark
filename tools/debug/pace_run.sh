#!/bin/bash
# tools/debug/pace_run.sh <name> [ride secs] - ride The Bronx with no window
# captures (they can disturb presentation) and print the pacing report.
cd "$(dirname "$0")/../.."
N=$1; RIDE=${2:-30}; PAD=logs/$N.pad; LOG=logs/$N.log; : > $PAD
RECOMP_SKIP_INTROS=1 RECOMP_PAD_LIVE=$PAD RECOMP_WATCHDOG_SECS=0 ./build/Release/bmx_after_dark.exe > $LOG 2>&1 &
for i in $(seq 1 200); do grep -q SFXMEN00 $LOG 2>/dev/null && break; sleep 1; done
sleep 6
for s in "start:200" "a:200" "a:200" "a:200"; do echo "$s" >> $PAD; sleep 6; done
for i in $(seq 1 120); do grep -aq 'level start' $LOG && break; sleep 1; done
sleep 45; echo "a:200" >> $PAD; sleep 6; echo "a:200" >> $PAD; sleep 6
T0=$(grep -ac 'PACE\] 10' $LOG)
(for k in $(seq 1 $((RIDE / 2))); do echo "lup+x:1500"; done) >> $PAD
sleep $RIDE
taskkill //F //IM bmx_after_dark.exe >/dev/null 2>&1; sleep 1
echo "== $N: $(grep -a 'GPU backend\|renderer:' $LOG | head -1 | cut -c1-80)"
grep -a 'PACE\] 10' $LOG | tail -n +$((T0 + 1)) | cut -c1-200
