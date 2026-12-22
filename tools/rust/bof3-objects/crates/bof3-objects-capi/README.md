# BOF3 objects C interface

Build on Linux x86-64 from the Rust workspace root.

```sh
RUSTFLAGS="-C relocation-model=pic" cargo build --release --locked -p bof3-objects-capi
sh crates/bof3-objects-capi/tests/check.sh target/release
```

Compile against `include/bof3objects.h` from the same build as `libbof3objects.a`. C and C++ clients must check ABI 1 before passing a request. The record schema is independently versioned as `bof3.objects/v1`. The library keeps no caller pointers and performs no file access.

Initialize every descriptor, including output padding fields represented in the header. Give each input a UTF-8 logical name and a byte buffer. Use original inputs for all calls. Query takes a JSON object with an entry index or object selector and an optional source. Export returns `objects.json` and the named blobs. Import and verify take those buffers and `edits.json` as package inputs. Verify also takes candidate buffers named like the originals. Supply additional required IDs as names with empty payloads. The query field stays empty outside query calls.

Keep all storage live and input buffers immutable through each call. Pass null only with zero length. Use at most 4096 input and output slots each, 255 bytes per name, 4096 query bytes and 1 GiB combined payload input. Allocate exclusive output descriptors and disjoint writable buffers. The caller releases all storage.

1. Set both descriptor sizes with `sizeof`. Ask for the count with no outputs.
2. Pass a zeroed descriptor array to describe. Read the names and required capacities.
3. Supply the same inputs and execute. On a capacity error discard the attempt, resize and retry. No destination receives a partial payload.

The status codes in the header distinguish incompatible versions, malformed inputs, missing files, stale packages, edit conflicts, insufficient capacity, negative verification and internal errors. Check the diagnostic string on failure. A negative verification returns a complete report with the first differing byte where known.

To compare against the Rust library, append five paths to the check command. Supply the original AREA001 and AREA024 archives, the Rust export manifest for that pair, a vertex edit document for AREA001 and the resulting AREA001 replacement. The client compares the native manifest and both complete outputs, tests a one-byte shortage and rejects a stale blob. Use local scratch files outside the checkout.
