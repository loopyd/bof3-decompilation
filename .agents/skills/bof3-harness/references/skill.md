# skill

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## generate

generate or check the bof3-harness skill from live registry metadata.

Owner: `harness.commands.skill` entry `main` kind `label`.

Usage:
```text
usage: bin/harness skill generate [-h] [--check] [--example]
```

Fields:
- `--check` -> `check` (flag default=False) - fail if generated skill files are stale

Request:

```json
{"argv":["skill","generate","--check"]}
```
