# setup

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

prepare repository toolchains.

Owner: `harness.commands.setup` entry `main` kind `passthrough`.

Fields:
- `component`
- `psyq_archive`
- `psyq_url`
- `force`

Request:

```json
[{"setup":{"component":"all"}}]
```
