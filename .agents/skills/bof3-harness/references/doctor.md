# doctor

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

inspect setup health.

Owner: `harness.commands.doctor` entry `main` kind `passthrough`.

Usage:
```text
usage: doctor [-h] [--root ROOT]
              [--component {all,psyqo,rz-psxdec,decomp-permuter,textures,audio}]
```

Fields:
- `--component` -> `component` (str choices=all,psyqo,rz-psxdec,decomp-permuter,textures,audio default="all")

Request:

```json
{"argv":["doctor"]}
```
