# Link BOF3 textures from C or C++

Use [bof3textures.h](include/bof3textures.h) and `libbof3textures.a` from the
same build. The version 1 interface supports Linux x86-64. All calls
work on memory buffers. Your application supplies the original archive
bytes, selects an asset and decides where to save the results.

## Build and link

Run these commands at the checkout root or the root of the extracted source
package. The offline build needs Rust 1.98.1 and the locked dependencies in
the Cargo cache.

```sh
workspace=tools/rust/bof3-textures
capi=$workspace/crates/bof3-textures-capi
build=build/tools/rust/bof3-textures
release=$build/release
cargo +1.98.1 build --offline --locked --release -p bof3-textures-capi \
  --manifest-path "$workspace/Cargo.toml" --target-dir "$build"
cc -std=c11 -I"$capi/include" "$capi/examples/roundtrip.c" \
  "$release/libbof3textures.a" -ldl -lpthread -lm -o "$release/roundtrip"
c++ -std=c++17 -I"$capi/include" "$capi/examples/roundtrip.cpp" \
  "$release/libbof3textures.a" -ldl -lpthread -lm -o "$release/roundtrip-cpp"
```

Run `sh "$capi/tests/check.sh" "$release"` to compile both examples and run
the C buffer checks without media. Append the directory of an extracted US
disc to test real PNG and APNG pairs and reconstruction of two archives.

## Export and rebuild an archive

Both examples read one entire archive from standard input. They resolve a
target, export the image and companion, check the error from a malformed
companion, rebuild the archive and verify it. The third argument
selects which result goes to standard output. Choose `target` or `report` for
JSON, `image` for PNG or APNG, `companion` for reconstruction data or `archive`
for the rebuilt file.

Set `root` to your extracted US disc. Use a new directory for the output.

```sh
root=out/extracted
name=BIN/BPLCHAR/BPLD012.EMI
request='{"target":"SLUS_004.22:BIN/BPLCHAR/BPLD012.EMI#entry-007","image":"png","context":{"root":0,"image":0,"palette":0}}'
output=$(mktemp -d)
"$release/roundtrip" "$name" "$request" image < "$root/$name" > "$output/sprite.png"
"$release/roundtrip" "$name" "$request" companion < "$root/$name" > "$output/sprite.bof3tex"
"$release/roundtrip-cpp" "$name" "$request" archive \
  "$output/sprite.png" "$output/sprite.bof3tex" < "$root/$name" > "$output/rebuilt.emi"
cmp "$root/$name" "$output/rebuilt.emi"
```

Both examples accept an edited image and its companion after the output
selector. Each checks that the companion matches the requested original,
repacks the edit and verifies the rebuilt archive. For animation, pass the
[animation context](../../docs/animation-context.json) as the JSON object in
`context`.

```sh
context=$(cat "$workspace/docs/animation-context.json")
request=$(printf '{"target":"SLUS_004.22:BIN/BPLCHAR/BPLD012.EMI#entry-007","image":"apng","context":%s}' "$context")
"$release/roundtrip-cpp" "$name" "$request" report < "$root/$name"
```

## Manage caller-owned buffers

- Use the logical US disc path for each `bof3textures_source.name`. Pass the
  UTF-8 byte count without a terminator. Supply every required archive once.
  Each name can contain up to 1,024 bytes. The JSON request uses the Rust
  `targets::Request` representation and can contain up to 1 MiB (1,048,576
  bytes). Larger requests and names return `BOF3TEXTURES_INVALID_INPUT`.
  A target ID for a different release returns `BOF3TEXTURES_UNSUPPORTED_RELEASE`.
- Keep every descriptor and span live for the entire synchronous call. Use
  the natural C alignment for each type. A nonempty span must fit in one
  allocation. A null pointer requires zero length. Every writable span must
  be separate from all other spans, including input arrays, descriptors and
  the count field. The library checks sizes and overlap. The caller must
  ensure every address refers to accessible storage.
- For `bof3textures_v1_resolve`, `bof3textures_v1_export` and
  `bof3textures_v1_verify`, zero all output descriptors and call once. Allocate
  each reported `size` in bytes, set `data` and `capacity`, then call again
  with the same inputs. Successful JSON outputs contain exactly `size` bytes
  without a trailing zero.
- For `bof3textures_v1_repack`, pass the image and companion with a null
  descriptor array, zero capacity and a writable count. Allocate that many
  zeroed `bof3textures_archive` descriptors. Call again to read the logical
  names and `bytes.size` values. Set every `bytes.data` and `bytes.capacity`
  before the final call. Supply the resulting named bytes to verification.
  The [C tests](tests/buffers.c) show a two-archive example.
- Check `result.status` after every call. The header defines all status values.
  On `BOF3TEXTURES_INSUFFICIENT_CAPACITY`, resize from the returned sizes or
  count and retry the whole operation. On failure, all payload bytes and
  archive names stay untouched. Each result holds its own NUL-terminated
  diagnostic. A `message_size` of at least `BOF3TEXTURES_MESSAGE_BYTES`
  indicates truncation. Release your buffers with your own allocator.

## Read all edit conflicts

After `BOF3TEXTURES_EDIT_CONFLICT`, call `bof3textures_v1_conflicts` with the
same image and companion and a zeroed output descriptor. Allocate the
reported `size` and repeat the call to retrieve the full UTF-8 diagnostic
without a trailing NUL. The report includes every conflicting source
location and its frame indices. The call repeats the import and retains no
state. A valid pair with no conflicts returns `BOF3TEXTURES_OK` and size
zero. A short buffer receives the required size and no payload.

To test an APNG pair with a known conflict, run
`"$release/capi/buffers" --conflicts IMAGE COMPANION` after the C checks.
The test queries the report size, tries a short buffer, then prints the
complete diagnostic after an exact-capacity retry.
