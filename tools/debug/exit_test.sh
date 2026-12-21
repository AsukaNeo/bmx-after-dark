#!/bin/bash
# tools/debug/exit_test.sh <name> <rights on the level select> - load that
# level, ride a little, then End Run > Yes > Level Select > Yes (the way back
# to the level select) and report whether the game still draws.
cd "$(dirname "$0")/../.."
N=$1; R=$2; PAD=logs/$N.pad; LOG=logs/$N.log; : > $PAD
RECOMP_SKIP_INTROS=1 RECOMP_PAD_LIVE=$PAD RECOMP_WATCHDOG_SECS=0 ./build/Release/bmx_after_dark.exe > $LOG 2>&1 &
p(){ echo "$1" >> $PAD; sleep ${2:-1.5}; }
for i in $(seq 1 200); do grep -q SFXMEN00 $LOG 2>/dev/null && break; sleep 1; done
sleep 6; p start:200 5; p a:200 5; p a:200 6
for j in $(seq 1 $R); do p right:150 1.2; done
p a:200 3
for i in $(seq 1 120); do grep -aq 'level start' $LOG && break; sleep 1; done
sleep 50; p a:200 6; p a:200 6; p lup:3000 4
p start:200 3; p up:150 1; p a:200 4; p down:150 1; p a:200 8      # End Run > Yes
p down:150 1; p a:200 5; p down:150 1; p a:200 25                  # Level Select > Yes
f1=$(grep -ac 'GPU-Z\] flip' $LOG); sleep 4; f2=$(grep -ac 'GPU-Z\] flip' $LOG)
python tools/debug/grab.py shots/$N 1 1 >/dev/null 2>&1
taskkill //F //IM bmx_after_dark.exe >/dev/null 2>&1; sleep 1
echo "== $N ($(grep -a 'level start' $LOG | head -1 | cut -c14-40)): $([ $f2 -gt $f1 ] && echo "still drawing ($f1 -> $f2)" || echo "STOPPED at flip $f1") $(grep -ac '\[CRASH\]' $LOG) crashes"
