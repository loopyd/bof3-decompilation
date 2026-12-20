# decomp

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## diagnose

diagnose one parent lift request.

Owner: `harness.commands.agent_run` entry `main` kind `passthrough`.

Fields:
- `request` (str, required)
- `expected_request_digest` (str, required)
- `output` (str, required)

Request:

```json
[{"decomp diagnose":{"request":"out/request.json","expected_request_digest":"REPLACE_WITH_VERIFIED_SHA256","output":"out/text-export"}}]
```

## audit

audit retained lift candidates.

Owner: `harness.commands.agent_run` entry `main` kind `passthrough`.

Fields:
- `diagnosis` (str, required)
- `proposal` (str, required)
- `expected_diagnosis_digest` (str, required)
- `expected_proposal_sha256` (str, required)
- `output` (str, required)
- `proposal_format` (str, choices=mission,unmeasured, default='mission')

Request:

```json
[{"decomp audit":{"diagnosis":"out/diagnosis.json","proposal":"out/proposal.json","expected_diagnosis_digest":"REPLACE_WITH_VERIFIED_SHA256","expected_proposal_sha256":"REPLACE_WITH_VERIFIED_SHA256","output":"out/text-export"}}]
```
