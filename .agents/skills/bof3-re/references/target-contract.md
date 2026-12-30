# Target contract

BOF3 binaries load independently. Identity: payload + verified load; EMI: shipped archive path + slot; function: `TARGET@0xADDRESS`. Keep equal payloads/addresses separate until relocatability and ownership proven. Original bytes, PS-X header and reviewed config outrank analysis.

| Fact | Owner |
| --- | --- |
| Binary/load/claims | `config/targets/<target>/target.toml` |
| Reviewed layout | Target `splat.yaml` |
| Execution options | `config/splat.yaml` |
| Local map | Target `symbols.txt` |
| SDK maps | `config/sdk/psyq.txt` (one line per symbol, every verified target@address) |
| Reviewed analysis | Target `reviewed.rz` |
| Authored C | Manifest-owned metadata-tagged `src/bof3/` |

Identity requires explicit `sources`/`support_sources`/`headers`/`psyq_source` claims and function `@source`/`@behavior`. Never infer from path; `source_dir` = historical Splat root only. One new lift per C source until source-consolidation owner accepts registry/native gates. No grouped grandfathering.

Private headers: `include/bof3/<subsystem>/`. Share only across multiple targets or for external contracts. Order: guard, includes, types, extern data, prototypes, macros/helpers. PsyQ signatures identify objects/addresses, official headers declare, Rizin locates sites. Require each. Keep SDK external and verified archive members in manifest. Record overlay and resident copies together by `target@address`. Splat/weak projections prefer local copy; reviewed `splat.yaml` lists shared and target maps only. Sort `name = 0xADDRESS;` rows with uppercase digits.

Generated `out/`, builds and analysis are disposable. Track generated PsyQ source only because compiled. Never hand-edit it or build/toolchain state. Never commit user media/source-bearing evidence. Stay in repo; preserve unrelated dirty work. Git/external mutation needs caller authority except bounded native-execution autonomy. Complete scope or report evidenced blocker and smallest remedy.

## Boundaries and data

PS-X `t_addr` at 0x18 = manifest load; `t_size` = payload size; file payload offset 0x800. Raw overlay offset 0. `runtime - load = payload offset`. Never load EMI at first function: leading pointer/count/data headers possible. Check original calls, prologue/returns and whole range before promotion. Plausible instruction or Splat label insufficient.

- Reserve `asm` for instructions. Text, byte/pointer blobs, count words, strings and handler tables → `rodata` with `T_` or role name. Split mixed blobs around functions at unchanged boundaries. Rename `func_` pointer tables and relabel segments. Preserve kind indentation or nested list triggers `unsupported Splat subsegment`. Rerun target `source splat`.
- Embedded data needs symbol type, not split: `name = 0xADDRESS; // type:jtbl`, branches `jtbl_label` and `label`. Parser preserves attributes, index marks data, whole asm preserves function addressing.
- `bof3_harness({"action":"analysis data-labels"})` scans every `asm` in 32-byte windows so mixed rows don't dilute evidence. Reports merged runs dominated by in-image pointers, printable text, repeats or zeros. Single window requires all pointers to exclude address-heavy code. `--check` exits 1 on findings. Promotion requires reviewed edit and target `source splat`. Mapped globals take `textbin` to clear `analysis index` function/global conflicts.
- Zeroed disc tables may fill at runtime: inspect producers/consumers. Companion overlays can coexist. Preserve reviewed cross-target pointers, never create local boundaries outside payload. Address alone proves nothing. On byte-match materialize proven owned BSS/initialized data with original contents, leave others extern, verify following addresses.

## Duplicate promotion

Hash + size suggests leads only. Verify reviewed ranges/original bytes, match deterministic representative, independently port second target with local names/declarations. Never spread partials.

Require two exact same-shape members across targets before sharing e.g. `include/<domain>/<role>_templates.h`. Normalize evidenced names first, parameterize actual differences only. Keep per-member metadata wrapper, declarations/map/Splat and native checks. No cross-overlay linked extern/wrapper call. Runtime service requires single SLUS implementation and EMI callsite evidence. Stable contract alone may justify shared header. No generic engine owner without real link target.
