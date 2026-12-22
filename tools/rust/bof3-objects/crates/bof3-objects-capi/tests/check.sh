#!/bin/sh
set -eu
lib=${1:?pass the build directory containing libbof3objects.a}
shift
base=$(dirname "$0")/..
work=$(mktemp -d)
trap 'rm -f "$work/c" "$work/cpp"; rmdir "$work"' EXIT
cc -std=c11 -Wall -Wextra -Werror -I"$base/include" "$base/tests/client.c" "$lib/libbof3objects.a" -ldl -lm -lpthread -o "$work/c"
c++ -std=c++17 -Wall -Wextra -Werror -I"$base/include" "$base/tests/client.c" "$lib/libbof3objects.a" -ldl -lm -lpthread -o "$work/cpp"
"$work/c" "$@"
"$work/cpp" "$@"
