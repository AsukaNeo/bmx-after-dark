#!/bin/bash
# tools/debug/imported_test.sh <first> <last> - load imported level k (0 =
# the first in mods/imported-levels/levels.txt) from the level select, ride,
# capture shots/imp_<k>, and report crashes, unresolved calls, frame rate.
cd "$(dirname "$0")/../.."
for k in $(seq $1 $2); do
  N=imp_$k; PAD=logs/$N.pad; LOG=logs/$N.log; : > $PAD
  RECOMP_SKIP_INTROS=1 RECOMP_PAD_LIVE=$PAD RECOMP_WATCHDOG_SECS=0 \
    ./build/Release/bmx_after_dark.exe > $LOG 2>&1 &
  for i in $(seq 1 90); do grep -q SFXMEN00 $LOG 2>/dev/null && break; sleep 1; done
  sleep 6
  for s in "start:200" "a:200" "a:200"; do echo "$s" >> $PAD; sleep 5; done
  for j in $(seq 1 $((8 + k))); do echo "right:150" >> $PAD; sleep 1.2; done
  echo "a:200" >> $PAD
  sleep 60; echo "a:200" >> $PAD; sleep 6; echo "a:200" >> $PAD; sleep 6
  (for j in 1 2 3 4 5 6; do echo "lup+x:1500"; done) >> $PAD
  rm -rf shots/$N; mkdir -p shots/$N
  python tools/debug/grab.py shots/$N 3 9 >/dev/null 2>&1
  alive=$(tasklist //FI "IMAGENAME eq bmx_after_dark.exe" //NH | grep -c bmx_after)
  taskkill //F //IM bmx_after_dark.exe >/dev/null 2>&1; sleep 2
  name=$(grep -a 'imported level' $LOG | head -1 | cut -c1-90)
  echo "== $k alive=$alive shots=$(ls shots/$N | wc -l) crash=$(grep -ac '\[CRASH\]' $LOG) unresolved=$(grep -aoE 'Failed to resolve VA 0x[0-9A-F]+' $LOG | sort -u | tr '\n' ' ') $(grep -a 'D3D flips' $LOG | tail -1 | cut -c13-60) | $name"
done
