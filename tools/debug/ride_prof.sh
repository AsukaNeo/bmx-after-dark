#!/bin/bash
# tools/debug/ride_prof.sh <name> <rights on the level select> [ride secs] - load
# that level, ride (circles with up/left + pumping), print the pacing lines.
# Extra env (RECOMP_PROF, RECOMP_INI, RECOMP_PB_BACKEND...) passes through.
cd "$(dirname "$0")/../.."
N=$1; R=$2; RIDE=${3:-40}; PAD=logs/$N.pad; LOG=logs/$N.log; : > $PAD
RECOMP_SKIP_INTROS=1 RECOMP_PAD_LIVE=$PAD RECOMP_WATCHDOG_SECS=0 ./build/Release/bmx_after_dark.exe > $LOG 2>&1 &
p(){ echo "$1" >> $PAD; sleep ${2:-1.5}; }
for i in $(seq 1 200); do grep -q SFXMEN00 $LOG 2>/dev/null && break; sleep 1; done
sleep 6; p start:200 5; p a:200 5; p a:200 6
for j in $(seq 1 $R); do p right:150 1.2; done
p a:200 3
for i in $(seq 1 120); do grep -aq 'level start' $LOG && break; sleep 1; done
sleep 50; p a:200 6; p a:200 6
T0=$(grep -ac 'PACE\] 10' $LOG)
(for k in $(seq 1 $((RIDE / 3))); do echo "lup:2000"; echo "lup+lleft:1000"; done) >> $PAD
sleep $RIDE
taskkill //F //IM bmx_after_dark.exe >/dev/null 2>&1; sleep 1
echo "== $N"
grep -a 'PACE\] 10\|frame times' $LOG | tail -n +$((T0 * 2 + 1)) | cut -c1-170
