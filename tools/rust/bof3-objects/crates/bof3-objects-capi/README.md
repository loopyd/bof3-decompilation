# BOF3 objects C interface

Build on Linux x86-64 from `tools/rust/bof3-objects`. Use Rust 1.98.1. For a shared module such as the Blender adapter, compile the static library with position-independent code.

```sh
RUSTFLAGS="-C relocation-model=pic" cargo build --release --locked -p bof3-objects-capi
sh crates/bof3-objects-capi/tests/check.sh target/release
```

Compile against `include/bof3objects.h` from the same build as `libbof3objects.a`. C and C++ clients must check ABI 1 before passing a request. The record schema is independently versioned as `bof3.objects/v1`. The library keeps no caller pointers and performs no file access.

Initialize every descriptor, including output padding fields represented in the header. Give each input a UTF-8 logical name and a byte buffer. Use original inputs for all calls. Pass a JSON object in the query buffer only for `bof3objects_query`. See the table below for the selectors and output names. Export returns `objects.json` and the named blobs. Import and verify take those buffers and `edits.json` as package inputs. Verify also takes candidate buffers named like the originals. Supply additional required IDs as names with empty payloads.

| Call | Request | Output |
| --- | --- | --- |
| Index | Original archives | `catalog.json` with archive records and dependencies |
| Query | `entry` or `object`, optionally `source` | `catalog.json` for the selection |
| Query | `source` and `material` with a quad record ID | `area/indices.u8` and `area/palettes.le16` |
| Query | `source` and `anchor` with a placement record ID | `anchor.json` with initial translation and yaw |
| Export | Original archives | `objects.json` and the referenced blobs |
| Import | Originals and edited package | Rebuilt buffers keyed by archive name |
| Verify | Originals, edited package, candidates and optional required IDs | `verification.json` |

Use the exact logical archive name for `source`. Select one query form per call. See [texture pages](../../README.md#query-a-conditional-area-texture-page) and [script anchors](../../README.md#query-an-area-script-anchor) for buffer layouts and runtime limits.

Keep all storage live and input buffers immutable through each call. Pass null only with zero length. Use at most 4096 input and output slots each, 255 bytes per name, 4096 query bytes and 1 GiB combined payload input. Allocate exclusive output descriptors and disjoint writable buffers. The caller releases all storage.

1. Set both descriptor sizes with `sizeof`. Ask for the count with no outputs.
2. Pass a zeroed descriptor array to describe. Read the names and required capacities.
3. Supply the same inputs and execute. On a capacity error discard the attempt, resize and retry. No destination receives a partial payload.

The status codes in the header distinguish incompatible versions, malformed inputs, missing files, stale packages, edit conflicts, insufficient capacity, negative verification and internal errors. Check the diagnostic string on failure. A negative verification returns a complete report with the first differing byte where known.

To compare against the Rust library, append five paths to the check command. Supply the original AREA001 and AREA024 archives, the Rust export manifest for that pair, a vertex edit document for AREA001 and the resulting AREA001 replacement. The client compares the native manifest and both complete outputs, tests a one-byte shortage and rejects a stale blob. Use local scratch files outside the checkout.
