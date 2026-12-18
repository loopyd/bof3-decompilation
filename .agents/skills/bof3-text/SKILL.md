---
name: bof3-text
description: Extract, analyze, search, safely modify BOF3 text with Rust tool; refine source coverage/codecs. Preserve source identities; separate verified banks, heuristic leads, runtime evidence.
---

# BOF3 text

Own Rust tool at `tools/rust/bof3-text` and its `bin/harness text` interface.
Complete US coverage first; record other builds separately.

Read [operations](references/operations.md) before extraction, analysis or edits.
Read [refinement](references/refinement.md) before investigating unknown sources or
changing tool. Runtime observations use [psx-emulator](../psx-emulator/SKILL.md);
consumer tracing uses [psx-rizin](../psx-rizin/SKILL.md).

Select source build and requested scope before acting. Retain input hashes and
write edits to new outputs. Report which sources and consumers were verified, the
checks performed, and gaps that remain. A known-bank round trip proves byte
preservation for that bank; full completion also requires complete source
inventory, original consumer evidence and byte verification. Rendering observations
are optional; report their limits separately.
