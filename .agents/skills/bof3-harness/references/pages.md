# pages

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

build progress pages or install the main-push hook.

Owner: `harness.pages.cli` entry `main` kind `passthrough`.

Usage:
```text
usage: bin/harness pages [-h] [--example]
                         {build,preview,publish,pre-push,install-hook} ...
```
Fields:
Subcommands:
- `build`: `-h/--help` -> `help` (flag); `--root` -> `root` (Path default=<repo-root>); `--revision` -> `revision` (str required); `--output` -> `output` (Path required); `--cache` -> `cache` (Path)
- `preview`: `-h/--help` -> `help` (flag); `--root` -> `root` (Path default=<repo-root>); `--revision` -> `revision` (str required); `--output` -> `output` (Path required)
- `publish`: `-h/--help` -> `help` (flag); `--root` -> `root` (Path default=<repo-root>); `--revision` -> `revision` (str required); `--remote` -> `remote` (str default="origin")
- `pre-push`: `-h/--help` -> `help` (flag); `--root` -> `root` (Path default=<repo-root>); `remote` (positional required); `url` (positional required)
- `install-hook`: `-h/--help` -> `help` (flag); `--root` -> `root` (Path default=<repo-root>)

Request:

```json
{"argv":["pages","install-hook"]}
```
