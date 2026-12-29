#!/bin/sh
# Build one app for the Mac simulator: sim/build.sh <dir> <outdir>
set -e
D="$1"; OUT="$2"
cd "$(dirname "$0")/.."
cc -O2 -g -std=gnu99 -Wall -Wno-deprecated-declarations -Dprogram_invocation_name=sim_name \
   -DUI_STATE_DIR="\"$OUT\"" -Isim -Icommon $(pkg-config --cflags freetype2) \
   -o "$OUT/$D" sim/sim.c common/ui.c common/app.c common/art.c common/cards.c \
   $(ls "$D"/*.c | grep -v '/test_\|/calib') \
   $(pkg-config --libs freetype2) -lm
