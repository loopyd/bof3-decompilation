# media

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## disc

inspect and extract original disc files.

Owner: `harness.media.disc` entry `main` kind `label`.

Usage:
```text
Usage: bof3-disk <extract|rebuild|replace|lba-json|checksum|verify> [options]
  -i input  -o output  -x extract-dir  -p project.xml  -r raw-root
  -c cue    -l log     -q quiet        -v verbose
  replace: -i image -o new-image --path ISO-file --replacement file
```

Request:

```json
{"argv":["media","disc","extract","-i","inputs/external/disc.cue","-o","out/extracted"]}
```

## str

inspect, validate or convert STR media.

Owner: `harness.commands.str_media` entry `main` kind `label`.

Usage:
```text
usage: bin/harness media str [-h] [--root ROOT] [--example]
                             {inspect,validate,convert} ...
```
Fields:
Subcommands:
- `inspect`: `-h/--help` -> `help` (flag); `source` (positional required); `--output-dir` -> `output_dir` (Path); `--json` -> `json` (flag default=False)
- `validate`: `-h/--help` -> `help` (flag); `source` (positional required); `--output-dir` -> `output_dir` (Path); `--json` -> `json` (flag default=False); `--expected-fps` -> `expected_fps` (float)
- `convert`: `-h/--help` -> `help` (flag); `source` (positional required); `--output-dir` -> `output_dir` (Path); `--json` -> `json` (flag default=False); `--fps` -> `fps` (float required); `-o/--out` -> `out` (Path)

Request:

```json
{"argv":["media","str","inspect","out/extracted/INTRO.STR"]}
```
