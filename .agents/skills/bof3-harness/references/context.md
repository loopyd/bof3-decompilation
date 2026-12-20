# context

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

assemble bounded worker/cleanup/reverse/review context.

Owner: `harness.commands.agent` entry `main` kind `passthrough`.

Fields:
- `role` (str, choices=agents,bof3-cleaner,bof3-lifter,bof3-macro,bof3-namer,bof3-reviewer,classifier,cleanup,oracle,planner,psx-emulator,researcher,reverse,review,reviewer,scout,worker, default='agents')
- `scope` (str)
- `section` (str)
- `lead` (str, default=[])
- `rename_to` (str)
- `mode` (str, choices=stable,compatibility, default='stable')

Request:

```json
[{"context":{"role":"agents"}}]
```
