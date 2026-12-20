# pages

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

build progress pages or install the main-push hook.

Owner: `harness.pages.cli` entry `main` kind `passthrough`.

Fields:
- `command` (str, required, choices=build,preview,publish,pre-push,install-hook)
Subcommands:
- `build`:
  - `revision` (str, required)
  - `output` (Path, required)
  - `cache` (Path)
- `preview`:
  - `revision` (str, required)
  - `output` (Path, required)
- `publish`:
  - `revision` (str, required)
  - `remote` (str, default='origin')
- `pre-push`:
  - `remote` (str, required)
  - `url` (str, required)
- `install-hook`:
  - no fields

Request:

```json
[{"pages":{"command":"preview","revision":"HEAD","output":"out/text-export"}}]
```
