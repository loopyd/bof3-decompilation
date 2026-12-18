# psyq

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## scan

scan reused PsyQ signatures.

Owner: `harness.commands.psyq` entry `main` kind `passthrough`.

Fields:
- `command` (str, required, choices=scan,calls,proposal)
Subcommands:
- `scan`:
  - `all` (flag)
- `calls`:
  - `all` (flag)
- `proposal`:
  - `all` (flag)

Request:

```json
[{"psyq scan":{"command":"scan","all":"true"}}]
```

## calls

list PsyQ signature calls.

Owner: `harness.commands.psyq` entry `main` kind `passthrough`.

Fields:
- `command` (str, required, choices=scan,calls,proposal)
Subcommands:
- `scan`:
  - `all` (flag)
- `calls`:
  - `all` (flag)
- `proposal`:
  - `all` (flag)

Request:

```json
[{"psyq calls":{"command":"scan","all":"true"}}]
```

## proposal

emit a PsyQ signature proposal.

Owner: `harness.commands.psyq` entry `main` kind `passthrough`.

Fields:
- `command` (str, required, choices=scan,calls,proposal)
Subcommands:
- `scan`:
  - `all` (flag)
- `calls`:
  - `all` (flag)
- `proposal`:
  - `all` (flag)

Request:

```json
[{"psyq proposal":{"command":"scan","all":"true"}}]
```

## import

stage PsyQ build headers.

Owner: `harness.commands.psyq_import` entry `main` kind `label`.

Fields:
- `version` (str, default='4.7')
- `archive` (Path)
- `archive_url` (str)
- `dest` (Path)
- `private_root` (Path)
- `force` (flag)

Request:

```json
[{"psyq import":{"version":"value"}}]
```
