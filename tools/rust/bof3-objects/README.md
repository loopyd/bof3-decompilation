# BOF3 objects

Use `bof3-objects` to inspect US EMI archives and edit supported AREA records. The tool follows shared records, checks proposed changes against the originals and verifies replacement archives before publication.

## Build and inspect a mesh

From the repository root with the US disc extracted under `out/extracted`, run the following commands.

```sh
bin/harness objects build
bin/harness objects query out/extracted/BIN/WORLD00/AREA001.EMI --object 0 --json
```

Use the returned record ID to distinguish meshes with the same selector. The [round trip](#command-line-round-trip) shows how to make and verify an edit. Use [textures](../bof3-textures/README.md) to change image or palette contents. Object edits change supported geometry, placement fields and texture bindings.

## Build without the harness

Run from the checkout or extracted source package root with Rust 1.98.1 and the locked dependencies in the Cargo cache. Preserve the sibling texture, geometry and EMI sources.

```sh
workspace=tools/rust/bof3-objects
build=build/tools/rust/bof3-objects
cargo +1.98.1 build --workspace --locked --offline --release --manifest-path "$workspace/Cargo.toml" --target-dir "$build"
"$build/release/bof3-objects" --help
sh "$workspace/crates/bof3-objects-capi/tests/check.sh" "$build/release"
```

Rust callers use [bof3_objects](crates/bof3-objects/src/lib.rs). For C, C++ or Cython, link [libbof3objects.a](crates/bof3-objects-capi/README.md) with the matching header. The last command checks C11 and C++17 clients on Linux x86-64.

## Source qualification

Treat a source as a logical archive and an exact edition of its bytes. Keep the archive name, whole-source SHA-256, table index, physical byte range and recorded RAM address together. Identical payloads in different entries retain separate identities.

A version 1 EMI has a MATH_TBL header and a table of 16-byte descriptors in the first 2048-byte sector. Read the descriptor count and payload sizes as little-endian integers. Advance to the next sector after each payload. Reject a table that crosses its sector or a payload that exceeds its source. An entry can contain code, graphics or unresolved data. Request a matching original and a bounded interpretation before allowing edits.

The evidence profile covers archive layout and the AREA records described below. A matching first word cannot establish a model type. Unknown entries and unverified driver records remain read-only.

## A code entry used as a negative control

For the US Track 1 source, the 342 user-data sectors starting at zero-based sector 235 reconstruct `BIN/BATTLE/BATTLE.EMI`. Each 2352-byte raw sector supplies 2048 bytes from offset 24. Compare the complete 700416-byte result to SHA-256 `74c4b1e4e5ab638c5af136e90e9f73cb103c7c11249715108332c59eee59c3cf` before using these offsets.

The header declares 16 entries. Descriptor 15 at table offset 0x100 gives length 0x208C4 and load address 0x80096800. The preceding entries place it at archive offset 0x8A000. Compare that slice to the binary selected by [the target manifest](../../../config/targets/emi/battle/battle/15/target.toml). The [segment layout](../../../config/targets/emi/battle/battle/15/splat.yaml) marks code and the manifest includes [a battle handler](../../../src/bof3/battle/stateAttackMinusClamp.c) at 0x800A0D64 inside the loaded range. That evidence qualifies the address mapping. It gives no grounds to interpret this handler as an object.

Keep originals, reconstructed slices and local captures outside source packages.

## Read AREA geometry

From the repository root, inspect the qualified US AREA001 archive in memory or with the CLI.

```sh
cargo run --manifest-path tools/rust/bof3-objects/Cargo.toml --locked -p bof3-objects-cli -- query out/extracted/BIN/WORLD00/AREA001.EMI --entry 13 --json
```

The Rust equivalent is `bof3_objects::catalog::inspect("BIN/WORLD00/AREA001.EMI", bytes)`. Supply the complete original archive. The call returns an in-memory catalog without opening files. Each entry's `objects` array pairs the original texture catalog record with typed placement, mesh or quad geometry. Add the entry offset to the record offset to locate its bytes in the archive. Use record IDs and dependency links to follow shared geometry across entries.

The texture catalog owns AREA script discovery and source qualification. Both tools use the `bof3-geometry` crate in the texture workspace for record layout and decoding. Confirmed coverage applies only to the listed records. Placement guards, dynamic slot availability, lighting, motion and draw order still depend on runtime state. The importer writes only supported fields in qualified records.

## Select a mesh and inspect its consumers

Use `--object 0` to select mesh 0 in the AREA directory. If several archives contain it, add `--source BIN/WORLD00/AREA001.EMI --entry 13`. The mesh selector is local to the directory. The record ID identifies the occurrence. Entry offsets start at the archive header. Record offsets and half-open `unresolved` ranges start at the entry payload.

```rust
use bof3_objects::{catalog, links};

fn inspect_mesh(bytes: &[u8]) -> Result<usize, catalog::Error> {
    let archives = [catalog::inspect("BIN/WORLD00/AREA001.EMI", bytes)?];
    let selected = catalog::select_object(&archives, 0, None, Some(13))?;
    let graph = links::dependencies(&archives)?;
    let id = &selected.object.record.id;
    Ok(graph.consumers.get(id.as_str()).map_or(0, Vec::len))
}

assert!(inspect_mesh(&[0; 32]).is_err());
```

Run `cargo test --locked -p bof3-objects repeated_mesh_selector` for two synthetic archives with mesh 7 at different offsets. Use `index --json` to see all reverse links and unresolved references. Query entry 8 in AREA001 to inspect palette consumers. A conditional reference identifies an upload that may change during play. It does not establish the current contents of VRAM.

## Object interchange

Call `interchange::export` with a slice of logical names and borrowed original buffers. Keep the original files available for verification and reconstruction. The returned package owns its manifest and blobs. No part of the API opens a file.

`objects.json` contains compact UTF-8 JSON with schema `bof3.objects/v1`. The profile and classifier identify the interpretation. Sources sort by logical name and carry full lengths, SHA-256 digests, qualified entries, decoded values, and unresolved spans. Records sort by qualified ID and reference the source and entry. Their offset and length locate bytes in the original archive. Ordinals count records in physical order within each entry. Mesh dependency order gives quad order within that mesh. Runtime draw order remains unknown. Links identify reverse consumers and unresolved targets.

Each quad record references a pair of blob ID and zero-based row index. The first blob is `blobs/000000.bin`. Its descriptor gives a byte offset, count, stride, element type and SHA-256. An archive set without quads has no blobs. Each little-endian `area-quad` row occupies 40 bytes.

| Byte range | Stored value |
| --- | --- |
| 0–1 | Unsigned palette selector, 0 through 15 |
| 2–25 | Four signed 16-bit XYZ triples in packet order |
| 26–31 | Signed 16-bit normal components, 12 fractional bits |
| 32–39 | Four unsigned byte UV pairs |

`edits.json` contains the same schema, `manifest_sha256` of the exact manifest bytes, and an `edits` array. Each edit names a qualified `record`, a `field`, an optional zero-based `element`, and the proposed integer `value`. Use `vertex-x`, `vertex-y`, `vertex-z`, `u` or `v` for corners 0 through 3. Scalar fields include `palette`, `direction` and `lighting`. See [packed texture edits](#inspect-source-texels) for `texture-uv` and `texture-clut`. Duplicate field selections fail. Offsets come from the originals.

Use `interchange::verify` to compare the supplied package with a fresh export of the originals. Keep the manifest and blobs unchanged. Send proposed field changes separately to `reconstruct::import`. It validates the package, plans edits with byte masks and returns complete replacement buffers keyed by archive name. Each result includes changed bytes and the selected records and their transitive consumers. An empty edit array returns an exact copy. Writing these buffers to disk remains the caller's responsibility.

## Verify a reconstruction

Pass originals, package, edit bytes, candidate buffers and required IDs to `verification::verify`. The report covers AREA records and complete archive bytes. It makes no claim about playback or rendering.

Each source lists its original and result digests. Identity checks the original against the export. Structure checks the EMI header, source length and readable geometry at the original locations. Dependencies remain unverified if any required ID is missing. Equality compares the entire candidate with the original. Intended edits compare reopened fields to submitted values. Preservation checks every bit outside the planned writes, including padding. A mismatch reports the first absolute offset and the expected and observed byte, with a record ID where available.

A valid edit can fail equality and still pass verification. An unedited source must match exactly. An inapplicable edit check means no field was selected in that source. Missing dependencies prevent acceptance even when all bytes match.

## Command-line round trip

Run from the repository root with a local extraction and a writable `out` directory. Use fresh subdirectories. The export creates a blank `edits.json` bound to the manifest. Leave it unchanged for a byte comparison or add an edit before importing.

```sh
bin/harness objects build
source=out/extracted/BIN/WORLD00/AREA001.EMI
bin/harness objects query "$source" --object 0 --json
bin/harness objects export "$source" --output out/object-package
bin/harness objects import "$source" --package out/object-package --output out/object-result
bin/harness objects verify "$source" --package out/object-package --candidate out/object-result --json
bin/harness objects package out/bof3-objects-source.zip
```

For a structured request, pipe this array to `bin/harness`. Check the response exit code before reading the JSON report from `stdout`.

```json
[{"objects query":{"arguments":["out/extracted/BIN/WORLD00/AREA001.EMI","--object","0","--json"]}}]
```

The executable at `build/tools/rust/bof3-objects/release/bof3-objects` takes the same domain arguments after `objects`. A verified result returns 0. Invalid sources, ambiguous selections, rejected edits, failed verification or publication errors return 1. Argument errors return 2. Pass `--require ID` to verify when a dependency must be present. Inspect the report even on failure. The package action requires `zip` and `unzip`. It writes a source ZIP with the Rust workspaces, local dependencies, public header, tests and licenses.

## Verify a generated fixture

Run `bin/harness objects verify --synthetic-quad before.bin --candidate after.bin --json` from the repository root. Each file holds one 40-byte AREA quad in the layout above. The baseline must have a valid palette selector. The report compares every byte, records both digests and identifies the first mismatch. An accepted synthetic report establishes equality for this fixture alone. Archive identity and dependency checks are inapplicable. Use the regular package workflow for original archives.

## Inspect source texels

A qualified AREA quad can include four `conditional_samples` in packet order. Follow the record's texture and palette dependencies to the source entries. Each sample identifies the texture byte within its entry, low or high nibble (0 or 1), four-bit index, palette byte within its entry and little-endian color word including bit 15. Keep each index even when two words match. Missing samples remain unresolved. The samples describe the original four-bit page at (704, 256) and the selected row-483 CLUT before runtime replacement. They do not prove which palette reached the display.

For a quad with conditional source samples, `texture-uv` sets one packed corner word with U in the low byte and V in the high byte. Set `element` to the packet corner, 0 through 3. The scalar `texture-clut` accepts CLUT values 0x78c0 through 0x78cf, encoded as JSON integers. Both edit the binding on the original quad. Neither modifies uploaded image or palette data. Combining these edits with a different `u`, `v` or `palette` value for the same bits fails before publication. Matching proposals merge.

### Query a conditional AREA texture page

Pass the qualified archive as an original input to `bof3objects_query`. Set `source` to its catalog name and `material` to the full quad record ID in the JSON query. This variant returns two buffers in place of catalog JSON.

- `area/indices.u8` contains 256 rows of 256 four-bit indices stored one per byte. The first byte is UV (0, 0) at VRAM word (704, 256).
- `area/palettes.le16` contains 16 banks of 16 little-endian words from row 483. Use the quad palette number as the bank. Preserve bit 15. Only word zero is transparent black.

The query follows the quad's own texture and palette links. Missing links or incomplete pages return status 3. The buffers describe initial uploads. Runtime replacements and page bypass can change the displayed texture.

### Query an AREA script anchor

For a qualified original, pass `source` and `anchor` (the full placement record ID) to `bof3objects_query`. Read `anchor.json` and check its schema, source digest and record ID. The translation uses game model units in X, Y, Z order. One map cell spans 128 units. Negative Z points up. The yaw is measured in 1/4096 turns around game Z. Positions use the initial terrain grid with the runtime height adjustment disabled. A half cell that needs a neighbor outside the grid remains unresolved. Placement guards, active slots and subsequent runtime motion are separate from this static transform.
