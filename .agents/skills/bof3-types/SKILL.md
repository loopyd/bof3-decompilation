---
name: bof3-types
description: Identify and refine types, fields, structs, layouts and function prototypes from original accesses and consumers. Inspect current declarations and uses, then apply evidence-backed representation edits directly within the authorized scope.
metadata:
  compatibility: "Linux; Python 3.12+; BOF3 repository harness; C89; Sony PlayStation; PsyQ 3.7"
  author: Saber7ooth
  version: "1.0.1"
  invocation: "$bof3-types"
  platform: "Sony PlayStation / PS1 / PSX"
---

# BOF3 types

## Task delegation

- Representation, casts and declaration movement: [Type application](references/type-application.md).
- Target contracts, declaration ownership, editing boundaries, recovery, lifting and byte gates: `$bof3-re`.
- Spelling only: `$bof3-naming`. Macro extraction: `$bof3-macros`.
- For a function-emitting template, verify the expanded signature, argument widths, storage and ABI for every emitted function. Keep metadata on each invocation. For an expression macro, check promotions, signedness and evaluation in each enclosing function. Neither form proves a shared type. Route shared definition edits separately.

## Workflow

1. Resolve target and selected functions. Inspect `bof3_harness({"action":"types"})` facts. For other views use `--kind uses`, `storage` or `all`. Missing or stale evidence blocks conclusions.
2. Before edits read Type application and `$bof3-re`. Prove layout and ABI from original instructions and all consumers, not indexed storage leads or casts.
3. Capture owned PRE, exact/partial measurements and all consumers. Edit authorized declarations and affected C directly. Serialize shared writes.
4. Follow Type application checks and independent semantic review. Record matches through `$bof3-re` only after current live byte gate.
5. Report accepted refinements, measured preservation, unresolved layouts and unfinished scope. Selected success does not complete a target.
