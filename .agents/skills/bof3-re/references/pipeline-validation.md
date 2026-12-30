# Compiler pipeline validation

Run for compiler/assembler/linker invocation changes, including:

- `config/compiler/variants.json`, `config/compiler/object-flags.cmake`, and `BOF3_OBJCOMPILER_` selection;
- `bin/cc`, maspsx, `bin/as`, linker adapters/toolchains, and their argument/path handling;
- compiler registry membership, compiler path/version selection, setup/discovery, and wrapper bootstraps that affect invocation.

Toolchain base/registry alone owns managed lifecycle. Setup, doctor and dispatch remain clients; flat compiler/linker adapters remain POSIX commands.

Run in order:

```sh
python -m pytest tools/python/tests/build/test_bin_cc_pipeline.py -v
python -m pytest tools/python/tests/build/test_asm_link.py -v
```

Then run live normal asm-diff and byte-match on every affected authored lift. Record compiler/flags/path, selector results and unsupported-host blockers. Wrapper tests alone never suffice. Source-only lifts exempt.
