# setup

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

prepare repository toolchains.

Owner: `harness.commands.setup` entry `main` kind `passthrough`.

Usage:
```text
usage: setup [-h] [--root ROOT]
             [--component {all,bios,pcsx-redux,psyqo,rz-psxdec,decomp-permuter,textures,audio}]
             [--psyq-archive PSYQ_ARCHIVE] [--psyq-url PSYQ_URL] [--force]
```

Fields:
- `--component` -> `component` (str choices=all,bios,pcsx-redux,psyqo,rz-psxdec,decomp-permuter,textures,audio default="all") - prepare everything or one toolchain component
- `--psyq-archive` -> `psyq_archive` (Path) - PsyQ 4.7 archive under inputs/
- `--psyq-url` -> `psyq_url` (str) - explicit PsyQ 4.7 archive URL
- `--force` -> `force` (flag default=False)

Request:

```json
{"argv":["setup","--component","pcsx-redux"]}
```
