# Text tool refinement

Read the [tooling contract](../../bof3-re/references/tooling-contract.md) before
harness or skill script edits. Read the
[target contract](../../bof3-re/references/target-contract.md) before target work.
Route native evidence through [psx-rizin](../../psx-rizin/SKILL.md) and runtime
observations through [psx-emulator](../../psx-emulator/SKILL.md).

## Choose the owner

Use `$rust-master` with the [text workspace](../../../../tools/rust/bof3-text/README.md).
Keep typed readers, selection, editing and verification in `crates/bof3-text`.
Keep unsafe pointer handling in `crates/bof3-text-capi` and paths, publication,
artifacts and packaging in `crates/bof3-text-cli`. Consult the
[Rust API](../../../../tools/rust/bof3-text/docs/rust-api.md) and
[C ABI](../../../../tools/rust/bof3-text/docs/c-abi.md). Use the linked texture
classifier. Cross-check audio extents independently. Preserve the text build's
independence from audio and MIPS tools.

## Close a source gap

Recheck the full US root against the current payload policy with
[coverage](../../../../tools/rust/bof3-text/docs/commands.md#coverage---root-dir---strict).
For changed inputs, distinguish an original identity failure from an
unclassified range. Consult the [field](../../../../tools/rust/bof3-text/docs/field.md),
[scenario](../../../../tools/rust/bof3-text/docs/scenario.md) and
[resident](../../../../tools/rust/bof3-text/docs/executables.md) readers.

Start from the specific range and actual US bytes. Identify its
loader and consumer, string addressing, encoding, boundaries, commands and any
shared or indirect references. Record addresses and byte ranges sufficient to
reproduce each conclusion. Executable, overlay, menu, name and description text
remain part of the full objective even when the known-bank export passes.

Pass raw Rizin inputs as absolute paths. The managed tool runs from its executable
directory.

A `textbin` target entry describes raw data in a code section. Its name does not
establish that those bytes are strings. Scanner quality, vocabulary agreement,
frequency and a plausible decoded preview are leads. Promotion requires consumer
evidence and original-byte reproduction.

Implement only the layout the evidence supports. Keep codecs and format logic in
Rust. The Python harness forwards arguments. Preserve existing classified-window
barriers and report unresolved bytes. Update the existing payload inventory and
reviewed target records in place. Every range must
remain known text, evidenced nontext, or unresolved.

For writes, bind documents to original archive bytes and identify every reference
before supporting relocation. Preserve bytes outside authorized allocations and
refuse unsupported growth. Migrate callers and docs. Remove superseded
parsers and paths.

## Verify and report

Run `just check-text`, affected harness units and `just check`. Use
disposable outputs to check deterministic coverage,
mutation detection, full known-bank round trips, capacity refusal, shared-row
consistency, stale provenance and source preservation. New regression tests require
the user's explicit request under this repository's rules.

Retain run evidence in ignored `out/` and task state in the owning OpenSpec change.
Keep maintained documentation about supported behavior and lasting limits.
Acceptance requires the full US source inventory, original consumer evidence,
encoding, references, safe packing and byte verification. Record regional support
separately. Rendering observations are optional and do not close source gaps.

For rendering claims, review completed, hash-checked captures. If edited bytes
reach RAM but the display does not change, trace the draw call and its source.
Another bank or a graphical label remains a possibility, not an established cause.
Byte checks alone do not prove rendering.
