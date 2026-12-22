# Development

## Workspace

The [text workspace](../Cargo.toml) keeps a lockfile separate from the linked
texture workspace. Build from the repository root with Rust 1.98.1, edition 2024,
and the dependencies pinned in `Cargo.lock`.

| Package | Responsibilities |
| --- | --- |
| [bof3-text](../crates/bof3-text) | In-memory source selection, analysis, discovery, search, editing and verification |
| [bof3-text-capi](../crates/bof3-text-capi) | [C ABI](c-abi.md), caller-owned buffers and static library |
| [bof3-text-cli](../crates/bof3-text-cli) | Arguments, logging, filesystem input, retained artifacts and staged publication |

The [Rust API](rust-api.md) describes the public operations and includes a
standalone example. Binary integration tests live with the CLI. The library
owns the codec, editor and filter ownership tests.

## Implementation boundaries

- `catalog.rs` resolves source and layout selections. Private readers under
  `readers/` decode banked, inline, record, monster and executable allocations.
- `codecs.rs`, `command.rs` and `models.rs` implement the command and literal
  grammar. A complete command can have a zero operand. A truncated command
  or an unmapped byte must retain a reversible byte spelling.
- `interchange/` checks the exported schema, source identity and immutable
  references before `pack.rs` plans writes. Change only allocated spans. Leave
  headers, pointer tables, gaps and unrelated bytes intact. Shared slots must
  agree. An unedited document must reproduce the complete original.
- `qualification/` owns US source evidence, texture exclusions, windows and
  admission policies. The texture library supplies classified graphics ranges.
  Update the interpretation fingerprint when reading rules change. Parser
  records cite [the bank reader](../crates/bof3-text/src/readers/extract.rs).
- `search/` and `textindex.rs` match visible phrases and check original bytes.
  Preserve row boundaries, command operands and exact offsets when extending
  the supported codecs.
- CLI `inputs.rs` and `storage.rs` own source loading and index refresh.
  `publication.rs` stages outputs beside their destinations, checks their
  contents and refuses existing edit destinations. `corpus.rs` publishes a
  complete checked directory only when every member succeeds.

## Validation

```sh
rustup run 1.98.1 cargo fmt --manifest-path tools/rust/bof3-text/Cargo.toml --all -- --check
rustup run 1.98.1 cargo clippy --workspace --all-targets --offline --locked \
  --manifest-path tools/rust/bof3-text/Cargo.toml --target-dir build/tools/rust/bof3-text -- -D warnings
rustup run 1.98.1 cargo test --workspace --release --offline --locked \
  --manifest-path tools/rust/bof3-text/Cargo.toml --target-dir build/tools/rust/bof3-text
```

The corpus tests require extracted US media and prepared artifacts.
Use the [setup guide](getting-started.md) before running them. The
[dialogue specification](../../../../docs/specs/formats/dialogue-text.md)
records the verified format and remaining limits.
