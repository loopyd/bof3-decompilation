---
name: bof3-text
description: Extract, analyze, search or safely modify BOF3 text with the Rust tool, or refine its source coverage and codecs. Preserve source identities and distinguish verified banks, heuristic leads and runtime evidence.
metadata:
  compatibility: "Codex and Pi; BOF3 repository harness; Python 3.10+"
  author: BOF3
  version: "1.0.0"
  invocation: "$bof3-text"
  platform: BOF3
---

# BOF3 text

Own the Rust text tool at `tools/rust/bof3-text` and its harness interface. Complete US coverage first and report other builds separately.

## Task delegation

| Task | Read first |
| --- | --- |
| Extract, pack, search, analyze, or validate text | [Operations](references/operations.md) |
| Investigate unknown sources, codecs, coverage, or tool changes | [Refinement](references/refinement.md) |
| Harness text commands | [bof3-harness skill](../bof3-harness/SKILL.md) |
| Runtime observation or consumer tracing | [psx-emulator](../psx-emulator/SKILL.md), [psx-rizin](../psx-rizin/SKILL.md) |

Select source build and requested scope before acting. Retain input hashes and write edits to separate outputs. Preserve byte identity for verified banks; distinguish heuristic leads and runtime evidence. Report verified sources/consumers, checks performed, and remaining gaps.
