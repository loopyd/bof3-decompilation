#!/bin/sh
set -eu

if [ "$#" -lt 1 ] || [ "$#" -gt 2 ]; then
    echo "usage: sh $0 RELEASE_DIRECTORY [EXTRACTED_MEDIA]" >&2
    exit 2
fi

package=$(dirname "$0")/..
archive=$1/libbof3textures.a
output=$1/capi
mkdir -p "$output"
for program in tests/buffers examples/roundtrip; do
    "${CC:-cc}" -std=c11 -Wall -Wextra -Werror -pedantic -I"$package/include" \
        "$package/$program.c" "$archive" -ldl -lpthread -lm -o "$output/${program##*/}"
done
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -pedantic -I"$package/include" \
    "$package/examples/roundtrip.cpp" "$archive" -ldl -lpthread -lm -o "$output/roundtrip-cpp"

shift
"$output/buffers" "$@"
if [ "$#" -eq 1 ]; then
    name=BIN/BPLCHAR/BPLD012.EMI
    request='{"target":"SLUS_004.22:BIN/BPLCHAR/BPLD012.EMI#entry-007","image":"png","context":{"root":0,"image":0,"palette":0}}'
    context=$(cat "$package/../../docs/animation-context.json")
    animation=$(printf '{"target":"SLUS_004.22:BIN/BPLCHAR/BPLD012.EMI#entry-007","image":"apng","context":%s}' "$context")
    for consumer in roundtrip roundtrip-cpp; do
        "$output/$consumer" "$name" "$request" archive < "$1/$name" > /dev/null
        "$output/$consumer" "$name" "$animation" archive < "$1/$name" > /dev/null
    done
fi
