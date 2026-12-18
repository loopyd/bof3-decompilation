# skill

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## generate

generate or check the bof3-harness skill from live registry metadata.

Owner: `harness.commands.skill` entry `main` kind `label`.

Fields:
- `check` (flag)

Request:

```json
[{"skill generate":{"check":"true"}}]
```
