# pages

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

build progress pages or export reviewed public data.

Owner: `harness.pages.cli` entry `main` kind `passthrough`.

Fields:
- `command` (str, required, choices=build,preview,export)
Subcommands:
- `build`:
  - `revision` (str, required)
  - `output` (Path, required)
  - `cache` (Path)
  - `public_inputs` (str)
- `preview`:
  - `revision` (str, required)
  - `output` (Path, required)
- `export`:
  - `revision` (str, required)
  - `output` (Path, required)

Request:

```json
[{"pages":{"command":"preview","revision":"HEAD","output":"out/text-export"}}]
```
