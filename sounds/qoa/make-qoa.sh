#!/usr/bin/env bash
# Converts ../original/loops/* to looping QOA files in loops/ here, and
# ../original/stingers/* to QOA files in stingers/ here, without a loop seam.
# Each output keeps the name of its original, so it maps to its license row.
#
# Needs: ffmpeg, and a host C compiler (gcc) to build third_party/qoa/qoaconv.c.
# Usage: sounds/qoa/make-qoa.sh
#
# Steps per file (the loop seam only for loops, not stingers):
#   1. Mono, 22.05 kHz, 16-bit WAV.
#   2. Loop seam: the first FADE seconds are crossfaded into the end, so the
#      last sample flows into the first one when playback wraps around.
#   3. QOA encode.
#   4. Loudness measurement, written to <name>.loudness next to <name>.qoa.
set -euo pipefail

# 22.05 kHz mono is the format picked in docs/requirements.md.
RATE=22050
# Top of the 1-2 s range in docs/requirements.md: rain is not stationary, so a
# longer overlap hides the seam better. It shortens the loop by the same 2 s.
FADE=2

here=$(cd "$(dirname "$0")" && pwd)
src=$here/../original
qoa_src=$here/../../third_party/qoa
tools=$here/../../build/qoa-tools
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

mkdir -p "$tools"
if [ ! -x "$tools/qoaconv" ]; then
    gcc -std=gnu99 -O3 "$qoa_src/qoaconv.c" -o "$tools/qoaconv" -lm
fi

# convert DIR LOOP: converts every sound in DIR to the matching folder here.
convert() {
    local dir=$1 loop=$2 out=$here${1#"$src"}
    mkdir -p "$out"
    for f in "$dir"/*.wav "$dir"/*.flac; do
        [ -e "$f" ] || continue
        name=$(basename "${f%.*}")
        mono=$tmp/$name.wav
        ffmpeg -nostdin -loglevel error -y -i "$f" -ac 1 -ar $RATE -c:a pcm_s16le "$mono"
        if [ "$loop" = 1 ]; then
            # Output = input[FADE..end] crossfaded into input[0..FADE].
            # qsin is equal-power, right for uncorrelated noise like rain.
            # Input 0 supplies the body, input 1 the head.
            ffmpeg -nostdin -loglevel error -y -i "$mono" -i "$mono" -filter_complex                 "[0]atrim=start=$FADE,asetpts=PTS-STARTPTS[a];[1]atrim=end=$FADE,asetpts=PTS-STARTPTS[b];[a][b]acrossfade=d=$FADE:c1=qsin:c2=qsin"                 -c:a pcm_s16le "$tmp/loop.wav"
            mv "$tmp/loop.wav" "$mono"
        fi
        "$tools/qoaconv" "$mono" "$out/$name.qoa"
        # EBU R128 loudness of what was encoded, so sounds can be level-matched when mixed.
        summary=$(ffmpeg -nostdin -nostats -i "$mono" -af ebur128=peak=true -f null - 2>&1 | sed -n '/Summary:/,$p')
        {
            echo "integrated_lufs=$(echo "$summary" | awk '/^ *I:/{print $2}')"
            echo "loudness_range_lu=$(echo "$summary" | awk '/^ *LRA:/{print $2}')"
            echo "true_peak_dbfs=$(echo "$summary" | awk '/^ *Peak:/{print $2}')"
        } > "$out/$name.loudness"
    done
}

convert "$src/loops" 1
convert "$src/stingers" 0
