# media

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## disc

inspect and extract original disc files.

Owner: `harness.media.disc` entry `main` kind `label`.

Fields:
- `path`
- `replacement`

Request:

```json
[{"media disc":{}}]
```

## str

inspect, validate or convert STR media.

Owner: `harness.commands.str_media` entry `main` kind `label`.

Fields:
- `source`
- `output_dir`
- `json`
- `expected_fps`
- `fps`
- `out`

Request:

```json
[{"media str":{}}]
```
