# bof3-text

Use `bof3_text` to select, search and edit verified US PlayStation text in memory.
Use `bof3-text` on disk or link `libbof3text.a` from C or C++ with `bof3text.h`.
The library requires the matching original bytes to validate and rebuild an editable JSON document.
An unverified scan hit cannot be used as a write target.

## Inspect an archive

From the full checkout, run the following commands on a US AREA archive.

```sh
bin/harness text build
bin/harness text index out/extracted/BIN/WORLD00/AREA000.EMI
bin/harness text query out/extracted/BIN/WORLD00/AREA000.EMI --grep McNeil -i
```

For a corpus search, start with [prepare and search](docs/getting-started.md#run). For a single archive, [extract, validate and pack](docs/README.md#quick-start) an editable document. Keep the original bytes and use a new output path. Validation checks the document. Packing also checks the selected source and available space.

## Build

Run from the root of the checkout or the extracted source package. Install Rust 1.98.1
and populate the Cargo cache from the included lockfile before an offline build.
The archive includes the sibling texture, geometry and EMI sources. Text builds need no
PlayStation compiler, game files or audio driver.

```sh
rustup run 1.98.1 cargo build --release --workspace --locked --offline \
  --manifest-path tools/rust/bof3-text/Cargo.toml \
  --target-dir build/tools/rust/bof3-text
build/tools/rust/bof3-text/release/bof3-text --help
sh tools/rust/bof3-text/crates/bof3-text-capi/tests/check.sh build/tools/rust/bof3-text/release
```

The last command builds and runs C11 and C++17 examples on Linux x86-64.
The [Rust example](crates/bof3-text/examples/memory_editor.rs) uses a
self-contained two-row archive.

## Use

- The [Rust API](docs/rust-api.md) covers source identities, selectors, editing and validation.
- The [C ABI](docs/c-abi.md) describes linking, caller-owned buffers and error recovery.
- The [command guide](docs/commands.md) covers individual files and corpus operations.
- The [format guide](docs/formats.md) describes the supported layouts and write limits.
- The [documentation index](docs/README.md) includes harness and development instructions.

To create a source ZIP, install `zip` and `unzip`, then run the following command
from the source root. Choose an unused output name in an existing directory.

```sh
build/tools/rust/bof3-text/release/bof3-text package bof3-text-source.zip --source-root .
```
