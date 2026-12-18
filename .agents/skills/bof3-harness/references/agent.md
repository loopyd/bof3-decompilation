# agent

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## context

assemble bounded worker/cleanup/reverse/review context.

Owner: `harness.commands.agent` entry `main` kind `label`.

Fields:
- `role` (str, choices=agents,classifier,cleanup,oracle,planner,researcher,reverse,review,reviewer,scout,worker, default='agents')
- `scope` (str)
- `lead` (str, default=[])
- `rename_to` (str)
- `mode` (str, choices=stable,compatibility, default='stable')

Request:

```json
[{"agent context":{"role":"agents"}}]
```
