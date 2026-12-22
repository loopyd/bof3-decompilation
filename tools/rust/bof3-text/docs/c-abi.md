# Text C ABI version 1

The [public header](../crates/bof3-text-capi/include/bof3text.h) declares the
C11 and C++17 interface for Linux x86-64. It uses the same [in-memory text
operations](rust-api.md) as Rust. The caller owns all storage and file access.
The archive requires neither the text command nor the audio archive at runtime.

## Build and link

Run these commands from the repository or unpacked source root with Rust
1.98.1, cached Cargo dependencies, `cc`, and `c++`.

```sh
rustup run 1.98.1 cargo build --release --offline --locked \
  --manifest-path tools/rust/bof3-text/Cargo.toml \
  --target-dir build/tools/rust/bof3-text --package bof3-text-capi
sh tools/rust/bof3-text/crates/bof3-text-capi/tests/check.sh build/tools/rust/bof3-text/release
```

Include `bof3text.h` and link your objects with
`build/tools/rust/bof3-text/release/libbof3text.a -ldl -lpthread -lm`.
Compare `bof3text_v1_abi_version()` with `BOF3TEXT_ABI_VERSION` before use.
The supported link includes one Rust static archive.

The check builds the [C exporter](../crates/bof3-text-capi/examples/export.c)
and [C++ repacker](../crates/bof3-text-capi/examples/repack.cpp) under
`release/capi`. It runs both against a synthetic EMI. Pass an extracted US disc
root as the second script argument to check an original battle bank too.

## Inputs and results

Zero-initialize `bof3text_input`. Set `sources` to an array of logical names
and complete, immutable original bytes. The library never opens a name as a
path. Keep the same names and originals throughout the edit. Set `request_json`
to a [versioned request](rust-api.md#native-request-format).

```json
{"schema":"bof3.text-request/v1","entry":0,"layout":"dialogue"}
```

Each operation returns one output. All JSON and source names are UTF-8 without a
trailing NUL. The [format reference](formats.md) covers the editable schemas.

| Operation | Additional input | Output |
| --- | --- | --- |
| `bof3text_v1_select`, `bof3text_v1_analyze` | Optional bank and row selectors | `bof3.text-selection/v1` with allocation offsets, capacities and references |
| `bof3text_v1_search` | Nonempty `grep` in the request | `bof3.text-search/v1` with ordered matches and literal byte spans |
| `bof3text_v1_export` | None | Complete editable layout, even with a row selector |
| `bof3text_v1_validate` | `document_json` | `bof3.text-validation/v1` |
| `bof3text_v1_repack` | `document_json` | Complete rebuilt binary source |
| `bof3text_v1_verify` | `document_json` and `rebuilt` | `bof3.text-verification/v1` |

Document operations reject bank and row selectors. Edit only allocated text
fields and keep shared copies identical. Verification returns `BOF3TEXT_OK`
for a completed comparison, even on mismatch. Check `matches` and
`first_difference`. The `unchanged` field compares the supplied bytes with the
original.

## Storage and retries

Pass a zeroed `bof3text_buffer` as the output to query its required `size`.
On success, allocate that many bytes and set `data` and `capacity`. Repeat
the call with the same inputs. Only a null data pointer with zero capacity
requests the size. A non-null pointer with zero capacity offers zero bytes.

Provide initialized, naturally aligned descriptors. Keep each span live in one
allocation through the call. A null data or array pointer requires a zero length
or count. No span can exceed `PTRDIFF_MAX` bytes or wrap the address space.
The limits are 65,536 sources, 1,024 bytes per name and 1,048,576 request bytes.
Every output descriptor and its entire capacity must be disjoint from all
other spans. Concurrent calls can share immutable inputs. The host must provide
accessible memory and exclusive access to writable spans.

## Errors

Inspect `bof3text_result.status` before consuming any output. A failed call
leaves the output payload untouched. The header defines the numeric statuses.
`BOF3TEXT_INSUFFICIENT_CAPACITY` reports the required host buffer size.
`BOF3TEXT_EDIT_CAPACITY` means the encoded edit violates a media allocation.
Changing host buffer capacity cannot make the edit fit.

The result includes a NUL-terminated `message`. Its original byte length
excluding NUL is `message_size`. The summary replaces embedded NULs with
`?` and truncates at a UTF-8 boundary. Pass `NULL` for `error_json` to use
only the summary.

For a full domain error, pass a zeroed `error_json` buffer. Repeat the failed
call with enough capacity for its reported `size`. A short diagnostic buffer
receives the required size without a partial copy. The original error status
persists even when the diagnostic fits. The `bof3.text-error/v1` JSON includes
the kind, message, source, entry, bank, affected rows, file offset, and needed
and available byte counts when known. Descriptor, source name, ABI limit and
internal failures return the summary alone. Correct the input and retry any
operation independently.
