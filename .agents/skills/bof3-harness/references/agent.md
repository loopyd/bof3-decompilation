# agent

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## context

assemble bounded worker/cleanup/reverse/review context.

Owner: `harness.commands.agent` entry `main` kind `label`.

Usage:
```text
usage: bin/harness agent context [-h] [--lead SELECTOR] [-> NEW]
                                 [--mode {stable,compatibility}] [--root ROOT]
                                 [{agents,classifier,cleanup,oracle,planner,researcher,reverse,review,reviewer,scout,worker}]
                                 [SCOPE ...]
```

Fields:
- `role` (positional optional choices=agents,classifier,cleanup,oracle,planner,researcher,reverse,review,reviewer,scout,worker default="agents")
- `scope` (positional optional) - cleanup request tokens or TARGET@0xADDRESS; EMI targets may use BIN/FAMILY/ARCHIVE.EMI#INDEX@0xADDRESS
- `--lead` -> `lead` (str default=[]) - explicit canonical source lead for cleanup naming-lane; never reads its payload
- `->/--rename-to` -> `rename_to` (str) - shell-safe transport for cleanup symbol/type OLD -> NEW
- `--mode` -> `mode` (str choices=stable,compatibility default="stable") - bounded tracked prefill (default) or legacy-compatible full context

Request:

```json
{"argv":["agent","context","worker"]}
```
