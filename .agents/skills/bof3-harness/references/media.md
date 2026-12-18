# media

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## disc

inspect and extract original disc files.

Owner: `harness.media.disc` entry `main` kind `label`.

Fields:
- forwarded arguments.

Request:

```json
{"argv":["media","disc","extract","-i","inputs/external/disc.cue","-o","out/extracted"]}
```

## str

inspect, validate or convert STR media.

Owner: `harness.commands.str_media` entry `main` kind `label`.

Fields:
Subcommands:
- `inspect`: `source` (positional required); `--output-dir` -> `output_dir` (Path); `--json` -> `json` (flag default=False)
- `validate`: `source` (positional required); `--output-dir` -> `output_dir` (Path); `--json` -> `json` (flag default=False); `--expected-fps` -> `expected_fps` (float)
- `convert`: `source` (positional required); `--output-dir` -> `output_dir` (Path); `--json` -> `json` (flag default=False); `--fps` -> `fps` (float required); `-o/--out` -> `out` (Path)

Request:

```json
{"argv":["media","str","inspect","out/extracted/INTRO.STR"]}
```
