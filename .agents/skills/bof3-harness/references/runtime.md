# runtime

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

Read [mission bounds](../../psx-emulator/references/runtime.md). Use `command=run` with BIOS, fresh output, one mission or script and an entry point. Pass mission strings in `argument`. Set `decode_json: true` to inspect the receipt in `result`.

inspect or execute an emulator mission.

Owner: `harness.runtime.cli` entry `main` kind `passthrough`.

Fields:
- `command` (str, required, choices=status,missions,catalog,run)
Subcommands:
- `status`:
  - no fields
- `missions`:
  - no fields
- `catalog`:
  - no fields
- `run`:
  - `bios` (Path, required)
  - `output` (Path, required)
  - `script` (Path)
  - `mission` (str)
  - `executable` (Path)
  - `audio_cold_capture` (str)
  - `audio_cooperative_capture` (str)
  - `origin` (Path)
  - `disc` (Path)
  - `replacement` (list[str], default=[])
  - `module` (list[str], default=[])
  - `input` (list[str], default=[])
  - `argument` (list[str], default=[])
  - `output_limit` (int, default=2097152)

Request:

```json
[{"runtime":{"command":"status"}}]
```
