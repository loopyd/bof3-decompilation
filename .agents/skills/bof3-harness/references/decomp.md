# decomp

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## diagnose

diagnose one parent lift request.

Owner: `harness.commands.agent_run` entry `main` kind `passthrough`.

Fields:
- `command` (str, required, choices=diagnose,audit)
Subcommands:
- `diagnose`:
  - `request` (str, required)
  - `expected_request_digest` (str, required)
  - `output` (str, required)
- `audit`:
  - `diagnosis` (str, required)
  - `proposal` (str, required)
  - `expected_diagnosis_digest` (str, required)
  - `expected_proposal_sha256` (str, required)
  - `output` (str, required)
  - `proposal_format` (str, choices=mission,unmeasured, default='mission')

Request:

```json
[{"decomp diagnose":{"command":"diagnose","request":"value","expected_request_digest":"value","output":"out/text-export"}}]
```

## audit

audit retained lift candidates.

Owner: `harness.commands.agent_run` entry `main` kind `passthrough`.

Fields:
- `command` (str, required, choices=diagnose,audit)
Subcommands:
- `diagnose`:
  - `request` (str, required)
  - `expected_request_digest` (str, required)
  - `output` (str, required)
- `audit`:
  - `diagnosis` (str, required)
  - `proposal` (str, required)
  - `expected_diagnosis_digest` (str, required)
  - `expected_proposal_sha256` (str, required)
  - `output` (str, required)
  - `proposal_format` (str, choices=mission,unmeasured, default='mission')

Request:

```json
[{"decomp audit":{"command":"diagnose","request":"value","expected_request_digest":"value","output":"out/text-export"}}]
```
