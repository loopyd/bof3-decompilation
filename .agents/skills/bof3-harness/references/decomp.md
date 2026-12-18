# decomp

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## diagnose

diagnose one parent lift request.

Owner: `harness.commands.agent_run` entry `main` kind `passthrough`.

Usage:
```text
usage: bin/harness decomp [-h] [--root ROOT] [--example] {diagnose,audit} ...
```
Fields:
Subcommands:
- `diagnose`: `-h/--help` -> `help` (flag); `request` (positional required); `--expected-request-digest` -> `expected_request_digest` (str required); `--output` -> `output` (str required)
- `audit`: `-h/--help` -> `help` (flag); `diagnosis` (positional required); `proposal` (positional required); `--expected-diagnosis-digest` -> `expected_diagnosis_digest` (str required); `--expected-proposal-sha256` -> `expected_proposal_sha256` (str required); `--output` -> `output` (str required); `--proposal-format` -> `proposal_format` (str choices=mission,unmeasured default="mission")

Request:

```json
{"argv":["decomp","diagnose","out/mission-request.json","--expected-request-digest","PIN","--output","out/reviews/lift-diagnosis/BEFORE"]}
```

## audit

audit retained lift candidates.

Owner: `harness.commands.agent_run` entry `main` kind `passthrough`.

Usage:
```text
usage: bin/harness decomp [-h] [--root ROOT] [--example] {diagnose,audit} ...
```
Fields:
Subcommands:
- `diagnose`: `-h/--help` -> `help` (flag); `request` (positional required); `--expected-request-digest` -> `expected_request_digest` (str required); `--output` -> `output` (str required)
- `audit`: `-h/--help` -> `help` (flag); `diagnosis` (positional required); `proposal` (positional required); `--expected-diagnosis-digest` -> `expected_diagnosis_digest` (str required); `--expected-proposal-sha256` -> `expected_proposal_sha256` (str required); `--output` -> `output` (str required); `--proposal-format` -> `proposal_format` (str choices=mission,unmeasured default="mission")

Request:

```json
{"argv":["decomp","audit"]}
```
