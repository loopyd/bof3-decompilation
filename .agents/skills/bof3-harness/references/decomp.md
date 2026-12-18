# decomp

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## diagnose

diagnose one parent lift request.

Owner: `harness.commands.agent_run` entry `main` kind `passthrough`.

Fields:
- `request`
- `expected_request_digest`
- `output`
- `diagnosis`
- `proposal`
- `expected_diagnosis_digest`
- `expected_proposal_sha256`
- `proposal_format`

Request:

```json
[{"decomp diagnose":{}}]
```

## audit

audit retained lift candidates.

Owner: `harness.commands.agent_run` entry `main` kind `passthrough`.

Fields:
- `request`
- `expected_request_digest`
- `output`
- `diagnosis`
- `proposal`
- `expected_diagnosis_digest`
- `expected_proposal_sha256`
- `proposal_format`

Request:

```json
[{"decomp audit":{}}]
```
