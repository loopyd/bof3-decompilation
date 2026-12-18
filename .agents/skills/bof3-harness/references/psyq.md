# psyq

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## scan

scan reused PsyQ signatures.

Owner: `harness.commands.psyq` entry `main` kind `passthrough`.

Fields:
- `all`

Request:

```json
[{"psyq scan":{}}]
```

## calls

list PsyQ signature calls.

Owner: `harness.commands.psyq` entry `main` kind `passthrough`.

Fields:
- `all`

Request:

```json
[{"psyq calls":{}}]
```

## proposal

emit a PsyQ signature proposal.

Owner: `harness.commands.psyq` entry `main` kind `passthrough`.

Fields:
- `all`

Request:

```json
[{"psyq proposal":{}}]
```

## import

stage PsyQ build headers.

Owner: `harness.commands.psyq_import` entry `main` kind `label`.

Fields:
- `version`
- `archive`
- `archive_url`
- `dest`
- `private_root`
- `force`

Request:

```json
[{"psyq import":{"version":"value"}}]
```
