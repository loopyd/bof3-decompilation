#!/bin/sh
set -eu

if [ "$#" -lt 1 ] || [ "$#" -gt 2 ]; then
    echo "usage: sh $0 RELEASE_DIRECTORY [EXTRACTED_MEDIA]" >&2
    exit 2
fi

package=$(dirname "$0")/..
archive=$1/libbof3text.a
output=$1/capi
mkdir -p "$output"
for program in tests/buffers examples/export; do
    "${CC:-cc}" -std=c11 -Wall -Wextra -Werror -pedantic -I"$package/include" \
        "$package/$program.c" "$archive" -ldl -lpthread -lm -o "$output/${program##*/}"
done
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -pedantic -I"$package/include" \
    "$package/examples/repack.cpp" "$archive" -ldl -lpthread -lm -o "$output/repack"

"$output/buffers" > "$output/memory.EMI"
request='{"schema":"bof3.text-request/v1","entry":0,"layout":"dialogue"}'
"$output/export" memory.EMI "$request" < "$output/memory.EMI" > "$output/memory.json"
"$output/repack" memory.EMI "$request" "$output/memory.json" < "$output/memory.EMI" > "$output/rebuilt.EMI"
cmp "$output/memory.EMI" "$output/rebuilt.EMI"

sed 's/Cat{end}/Cats{end}/' "$output/memory.json" > "$output/too-long.json"
if "$output/repack" memory.EMI "$request" "$output/too-long.json" \
    < "$output/memory.EMI" > "$output/rejected.EMI" 2> "$output/error.json"; then
    exit 1
fi
test ! -s "$output/rejected.EMI"
grep -q '"kind":"capacity"' "$output/error.json"
sed 's/Cat{end}/Dog{end}/' "$output/memory.json" > "$output/edit.json"
"$output/repack" memory.EMI "$request" "$output/edit.json" < "$output/memory.EMI" > "$output/edited.EMI"
"$output/export" memory.EMI "$request" < "$output/edited.EMI" > "$output/check.json"
grep -q 'Dog{end}' "$output/check.json"
"$output/repack" memory.EMI "$request" "$output/edit.json" report < "$output/memory.EMI" > "$output/report.json"
grep -q '"matches":true' "$output/report.json"
grep -q '"unchanged":false' "$output/report.json"

if [ "$#" -eq 2 ]; then
    name=BIN/ETC/AFLDKWA.EMI
    request='{"schema":"bof3.text-request/v1","entry":0,"layout":"battle"}'
    "$output/export" "$name" "$request" < "$2/$name" > "$output/battle.json"
    "$output/repack" "$name" "$request" "$output/battle.json" < "$2/$name" > "$output/battle.EMI"
    cmp "$2/$name" "$output/battle.EMI"
fi
