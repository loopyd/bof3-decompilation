# doctor

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

inspect setup health.

Owner: `harness.commands.doctor` entry `main` kind `passthrough`.

Fields:
- `component` (str, choices=all,psyqo,rz-psxdec,decomp-permuter,text,audio,textures,objects, default='all')

Request:

```json
[{"doctor":{"component":"all"}}]
```
