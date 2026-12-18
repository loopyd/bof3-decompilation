# runtime

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

inspect or execute an emulator mission.

Owner: `harness.runtime.cli` entry `main` kind `passthrough`.

Fields:
- `bios`
- `output`
- `script`
- `mission`
- `executable`
- `audio_cold_capture`
- `audio_cooperative_capture`
- `origin`
- `disc`
- `replacement`
- `module`
- `input`
- `argument`
- `output_limit`

Request:

```json
[{"runtime":{}}]
```
