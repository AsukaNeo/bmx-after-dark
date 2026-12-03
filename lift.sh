#!/bin/bash
# usage: ./lift.sh [run.log]  -- (seed from a run's log,) lift the XBE to C, then build
set -eo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
XBE="$ROOT/game/default.xbe"
SPIN="--spin-wait 0x0019C0DB --spin-wait 0x0019C47A --spin-wait 0x0015273E"
SECTIONS=D3DX,DSOUND,WMADEC,XMV,D3D,XGRPH,XPP,DOLBY
cd "$ROOT/../xboxrecomp"
AJ=tools/disasm/output/default_analysis.json
mkdir -p tools/disasm/output
[ -f $AJ ] || py -3 -m tools.xbe_parser "$XBE" --json $AJ --quiet
if [ -n "$1" ]; then
  py -3 -m tools.seed_from_log "$ROOT/$1" "$XBE" --functions tools/disasm/output/functions.json --seeds "$ROOT/seeds/seed_functions.json" --analysis-json $AJ
fi
py -3 -m tools.disasm "$XBE" --analysis-json $AJ --text-only --extra-sections $SECTIONS --seed-functions "$ROOT/seeds/seed_functions.json" | tail -5
py -3 -m tools.func_id "$XBE" | tail -3
py -3 -m tools.abi_analysis "$XBE" | tail -3
py -3 -m tools.recomp "$XBE" --all --split 250 --back-edge-yield $SPIN --gen-dir "$ROOT/src/recomp/gen" --exclude-manual "$ROOT/src/recomp_manual.c" 2>&1 | tail -8
