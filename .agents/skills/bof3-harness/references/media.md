# media

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## disc

inspect and extract original disc files.

Owner: `harness.media.disc` entry `main` kind `label`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"media disc":{"arguments":["extract","-i","inputs/external/disc.cue","-o","out/extracted"]}}]
```

## str

inspect, validate or convert STR media.

Owner: `harness.commands.str_media` entry `main` kind `label`.

Fields:
- `command` (str, required, choices=inspect,validate,convert)
Subcommands:
- `inspect`:
  - `source` (Path, required)
  - `output_dir` (Path)
  - `json` (flag)
- `validate`:
  - `source` (Path, required)
  - `output_dir` (Path)
  - `json` (flag)
  - `expected_fps` (float)
- `convert`:
  - `source` (Path, required)
  - `output_dir` (Path)
  - `json` (flag)
  - `fps` (float, required)
  - `out` (Path)

Request:

```json
[{"media str":{"command":"inspect","source":"out/extracted/MOVIE.STR"}}]
```
