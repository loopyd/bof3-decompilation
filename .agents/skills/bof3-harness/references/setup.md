# setup

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

prepare repository toolchains.

Owner: `harness.commands.setup` entry `main` kind `passthrough`.

Fields:
- `component` (str, choices=all,bios,pcsx-redux,psyqo,rz-psxdec,decomp-permuter,text,audio,textures,objects, default='all')
- `psyq_archive` (Path)
- `psyq_url` (str)
- `force` (flag)

Request:

```json
[{"setup":{"component":"all"}}]
```
