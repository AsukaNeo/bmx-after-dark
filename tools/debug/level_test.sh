#!/bin/bash
# tools/debug/level_test.sh <first> <last> - with unlock_all on, load level
# n (0 = The Bronx, in level-select order), ride it, capture shots/lvt<n>,
# and report crashes, unresolved calls and refused draws. One run per level.
cd "$(dirname "$0")/../.."
for n in $(seq $1 $2); do
  N=lvt$n; PAD=logs/$N.pad; LOG=logs/$N.log; : > $PAD
  BAD_UNLOCK_ALL=1 RECOMP_SKIP_INTROS=1 RECOMP_PAD_LIVE=$PAD RECOMP_WATCHDOG_SECS=0 \
    ./build/Release/bmx_after_dark.exe > $LOG 2>&1 &
  PID=$!
  for i in $(seq 1 90); do grep -q SFXMEN00 $LOG 2>/dev/null && break; sleep 1; done
  sleep 6
  for s in "start:200" "a:200" "a:200"; do echo "$s" >> $PAD; sleep 5; done
  sleep 2; for k in $(seq 1 $n); do echo "right:150" >> $PAD; sleep 1.5; done
  echo "a:200" >> $PAD
  # wait for the level's intro card, then continue (A) and ride
  sleep 55; echo "a:200" >> $PAD; sleep 6; echo "a:200" >> $PAD; sleep 6
  (for k in 1 2 3 4 5 6 7; do echo "lup+x:1500"; done) >> $PAD
  mkdir -p shots/$N
  python tools/debug/grab.py shots/$N 3 12 >/dev/null 2>&1
  python tools/debug/sheet.py shots/$N shots/$N.png 0 >/dev/null
  alive=$(tasklist //FI "IMAGENAME eq bmx_after_dark.exe" //NH | grep -c bmx_after)
  taskkill //F //PID $(tasklist //FI "IMAGENAME eq bmx_after_dark.exe" //FO CSV //NH | cut -d'"' -f4) >/dev/null 2>&1
  wait $PID 2>/dev/null
  echo "== level $n alive=$alive crash=$(grep -c '\[CRASH\]' $LOG) unresolved=$(grep -oE 'Failed to resolve VA 0x[0-9A-F]+' $LOG | sort -u | tr '\n' ' ') rejected=$(grep -c 'rejected:' $LOG) decodefail=$(grep 'texture decode failed' $LOG | grep -oE 'fmt 0x[0-9A-F]+' | sort -u | tr '\n' ' ') $(grep -E 'D3D flips' $LOG | tail -1 | cut -c1-70)"
done
