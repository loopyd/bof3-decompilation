#!/bin/sh
set -eu

if [ "$#" -lt 1 ] || [ "$#" -gt 2 ]; then
    echo "usage: sh $0 RELEASE_DIRECTORY [EXTRACTED_MEDIA]" >&2
    exit 2
fi

package=$(dirname "$0")/..
archive=$1/libbof3audio.a
output=$1/capi
mkdir -p "$output"
for program in tests/buffers examples/export; do
    "${CC:-cc}" -std=c11 -Wall -Wextra -Werror -pedantic -I"$package/include" \
        "$package/$program.c" "$archive" -ldl -lpthread -lm -o "$output/${program##*/}"
done
for program in repack playback; do
    "${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -pedantic -I"$package/include" \
        "$package/examples/$program.cpp" "$archive" -ldl -lpthread -lm -o "$output/$program"
done

work=$(mktemp -d "$output/check.XXXXXXXX")
trap 'rm -r -- "$work"' EXIT
empty='{"schema":"bof3.audio-request/v1","options":{}}'
audio='{"schema":"bof3.audio-request/v1","options":{"mode":"audio"}}'
music='{"schema":"bof3.audio-request/v1","options":{"mode":"music"}}'
bank='{"schema":"bof3.audio-request/v1","options":{"bank":{"reference_rate":44100}}}'
cue='{"schema":"bof3.audio-request/v1","options":{"xa":{"kind":"cue","id":"8192","arithmetic":"split_floor","history":"continuous_selected_stream"}}}'
stream='{"schema":"bof3.audio-request/v1","options":{"xa":{"kind":"stream","id":"1","arithmetic":"split_floor","history":"continuous_selected_stream"}}}'
song='{"schema":"bof3.audio-request/v1","options":{"music":{"loops":2,"allow_approximations":true}}}'
note='{"schema":"bof3.audio-request/v1","options":{"selection":{"effects":{"header_entry":0,"body_entry":1,"history":"cold","duration_frames":2831,"release_frames":882,"safety_frames":44100,"selection":{"kind":"sdk_note","note":{"voice":7,"program":0,"tone":0,"key":60,"fine":0,"left":100,"right":100}}}}}}'

round_trip() {
    "$output/export" export "$1" "$work/$4" "$3" > "$work/$4.export.json"
    "$output/repack" "$2" "$work/$4" "$work/$4.rebuilt" > "$work/$4.pack.json"
    cmp "$3" "$work/$4.rebuilt"/*/*."${3##*.}"
    "$output/export" verify "$empty" - "$work/$4.rebuilt"/*/*."${3##*.}" "$3" > "$work/$4.verify.json"
    grep -q '"whole_file":{"status":"pass"' "$work/$4.verify.json"
    grep -q '"rendering":{"status":"missing_evidence"' "$work/$4.verify.json"
}

"$output/buffers" "$work/bank.EMI" > "$work/pair.STR"
round_trip "$bank" "$audio" "$work/bank.EMI" bank
round_trip "$stream" "$audio" "$work/pair.STR" stream
"$output/export" render "$note" "$work/render" "$work/bank.EMI" > "$work/render.json"
grep -q '"output_frames":3713' "$work/render.json"
"$output/playback" "$note" "$work/bank.EMI" > "$work/playback.pcm"
tail -c +45 "$work/render/render.wav" | cmp - "$work/playback.pcm"

wav=$(printf '%s' "$work"/stream/xa/*/audio.wav)
printf '\220\001' | dd of="$wav" bs=1 seek=44 conv=notrunc 2>/dev/null
"$output/repack" "$audio" "$work/stream" "$work/edited" > "$work/edit.json"
grep -q '"changed_sectors":\[0\]' "$work/edit.json"
grep -q '"channel_loss":\[' "$work/edit.json"
cmp -i 2336 "$work/pair.STR" "$work"/edited/streams/*.STR
"$output/export" verify "$empty" - "$work"/edited/streams/*.STR "$work/pair.STR" > "$work/edit.verify.json"
grep -q '"whole_file":{"status":"fail"' "$work/edit.verify.json"

printf 'unreferenced' > "$work/stream/extra"
if "$output/repack" "$audio" "$work/stream" "$work/rejected" > "$work/result" 2> "$work/error"; then
    exit 1
else
    test "$?" -eq 3
fi
test ! -e "$work/rejected"
test ! -s "$work/result"
grep -q '"kind":"conflict"' "$work/error"
grep -q 'extra' "$work/error"

if [ "$#" -eq 2 ]; then
    round_trip "$bank" "$audio" "$2/BIN/BGM/BGM000.EMI" bgm
    round_trip "$song" "$music" "$2/BIN/BGM/BGM004.EMI" music
    round_trip "$cue" "$audio" "$2/BIN/SCE_XA/VOICE.STR" cue
    views='{"schema":"bof3.audio-request/v1","options":{"xa":{"kind":"views","arithmetic":"split_floor","history":"continuous_selected_stream"}}}'
    "$output/export" export "$views" "$work/views" "$2/BIN/SCE_XA/VOICE.STR" > "$work/views.json"
    manifest=$(grep -l '/cue=8192/' "$work"/views/xa/*/xa.xml)
    printf '\220\001' | dd of="${manifest%/*}/audio.wav" bs=1 seek=44 conv=notrunc 2>/dev/null
    if "$output/repack" "$audio" "$work/views" "$work/conflict" > "$work/result" 2> "$work/error"; then
        exit 1
    else
        test "$?" -eq 3
    fi
    test ! -e "$work/conflict"
    test ! -s "$work/result"
    grep -q 'overlapping views at sector 0' "$work/error"
    grep -q '/cue=8192/' "$work/error"
fi
