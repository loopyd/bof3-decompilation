# agent

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## context

assemble bounded worker/cleanup/reverse/review context.

Owner: `harness.commands.agent` entry `main` kind `label`.

Fields:
- `role`
- `scope`
- `lead`
- `rename_to`
- `mode`

Request:

```json
[{"agent context":{"role":"agents"}}]
```
