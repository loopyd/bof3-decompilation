# runtime

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

inspect or execute an emulator mission.

Owner: `harness.runtime.cli` entry `main` kind `passthrough`.

Usage:
```text
usage: bin/harness runtime [-h] [--root ROOT] [--example]
                           {status,missions,catalog,run} ...
```
Fields:
Subcommands:
- `status`: `-h/--help` -> `help` (flag)
- `missions`: `-h/--help` -> `help` (flag)
- `catalog`: `-h/--help` -> `help` (flag)
- `run`: `-h/--help` -> `help` (flag); `--bios` -> `bios` (Path required); `--output` -> `output` (Path required); `--script` -> `script` (Path); `--mission` -> `mission` (str); `--executable` -> `executable` (Path); `--audio-cold-capture` -> `audio_cold_capture` (str); `--audio-cooperative-capture` -> `audio_cooperative_capture` (str); `--origin` -> `origin` (Path); `--disc` -> `disc` (Path); `--replacement` -> `replacement` (str default=[]); `--module` -> `module` (str default=[]); +3 more

Request:

```json
{"argv":["runtime","status"]}
```
