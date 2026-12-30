---
name: bof3-macros
description: Find, edit, and apply useful macro extractions; review existing abstractions; raise combiner leads; and inspect native macro consumers.
metadata:
  compatibility: "Linux; Python 3.12+; BOF3 repository harness; C89; Sony PlayStation 1; PsyQ 3.7"
  author: Saber7ooth
  version: "1.0.1"
  invocation: "$bof3-macros"
  platform: "Sony PlayStation / PS1 / PSX"
---

# BOF3 macros

A function template expands a standalone invocation into a complete C definition. Identify it by the bound definition ID and the emitted symbol for each selector. Expression and statement macros inside a function do not establish function identity, a lift donor or a combiner family. Keep their metadata on the enclosing definition.

Lift handoffs reuse existing definitions. Reject single-purpose wrappers. New function templates require explicit extraction authority, a common operation and at least three useful disjoint uses. Keep unrelated operations in ordinary C.

For `BOF3_MACRO_PREVIEW SELECTOR`, request one `macros packet` with `compare:true` and return evidence only. For `BOF3_MACRO_FRESH SELECTOR`, omit `compare`. Use the packet prefill instead of preflight and stop on selector, donor, range hash or definition drift. Verify original ranges, target bindings, definition, declarations and invocation. A donor comparison uses the donor profile, not the target gate. Preview writes nothing. With fresh lift authority, create one new `src/bof3/<family>/<name>.c`, include the unchanged header, attach target metadata directly above the invocation and update only the target claim and Splat placement. Run packet `check` and `gate` again after metadata edits. Verify the new source, consumers and metadata under the target profile. Send compatible groups to the parent for `combiner packet` after independent review.

## Task delegation

- Discovery and extraction value: [Selection](references/selection.md).
- Review or invocation reuse: [Existing abstractions](references/existing-abstractions.md).
- Before edits or recovery: [Application](references/application.md) and `$bof3-re`. Delegate native builds, compiler execution, lifting and match repair to `$bof3-re`.

## Workflow

1. Bind target, members, paths and mission limits. For discovery, follow selection preflight once. Reuse startup evidence and coverage. Escalate only new candidates.
2. Inspect every selected member. Stop if selection fails instruction floor, top N, use count, size-first ranking or human value.
3. Apply authorized changes only. Run `bof3_harness({"action":"macros","args":{"command":"check"}})`, then one `bof3_harness({"action":"lift gate"})` per affected target covering all affected selectors. Require full consumer coverage and independent review.
4. Return scope, parameter mapping, edits or no-op reason, consumer gates, review and open duties. Send verified lessons and corrections to parent for one Hindsight and skill update. One extraction never closes a campaign.

## Restrictions

Discovery is read-only. Requery `bof3_harness({"action":"macros"})` only for distinct gaps. For stale analysis use `list` or `check` for serialized refresh and one retry. Never edit caches. Failed recovery means unavailable, not no-match. Never apply unverified matches.
