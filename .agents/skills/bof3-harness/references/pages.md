# pages

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

build progress pages or install the main-push hook.

Owner: `harness.pages.cli` entry `main` kind `passthrough`.

Fields:
Subcommands:
- `build`: `--revision` -> `revision` (str required); `--output` -> `output` (Path required); `--cache` -> `cache` (Path)
- `preview`: `--revision` -> `revision` (str required); `--output` -> `output` (Path required)
- `publish`: `--revision` -> `revision` (str required); `--remote` -> `remote` (str default="origin")
- `pre-push`: `remote` (positional required); `url` (positional required)
- `install-hook`: no options

Request:

```json
{"argv":["pages","install-hook"]}
```
