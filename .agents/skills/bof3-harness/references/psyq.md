# psyq

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## scan

scan reused PsyQ signatures.

Owner: `harness.commands.psyq` entry `main` kind `passthrough`.

Fields:
Subcommands:
- `scan`: `--all` -> `all` (flag default=False)
- `calls`: `--all` -> `all` (flag default=False)
- `proposal`: `--all` -> `all` (flag default=False)

Request:

```json
{"argv":["psyq","scan","--all"]}
```

## calls

list PsyQ signature calls.

Owner: `harness.commands.psyq` entry `main` kind `passthrough`.

Fields:
Subcommands:
- `scan`: `--all` -> `all` (flag default=False)
- `calls`: `--all` -> `all` (flag default=False)
- `proposal`: `--all` -> `all` (flag default=False)

Request:

```json
{"argv":["psyq","calls","--all"]}
```

## proposal

emit a PsyQ signature proposal.

Owner: `harness.commands.psyq` entry `main` kind `passthrough`.

Fields:
Subcommands:
- `scan`: `--all` -> `all` (flag default=False)
- `calls`: `--all` -> `all` (flag default=False)
- `proposal`: `--all` -> `all` (flag default=False)

Request:

```json
{"argv":["psyq","proposal","--all"]}
```

## import

stage PsyQ build headers.

Owner: `harness.commands.psyq_import` entry `main` kind `label`.

Fields:
- `--version` -> `version` (str default="4.7")
- `--archive` -> `archive` (Path)
- `--archive-url` -> `archive_url` (str)
- `--dest` -> `dest` (Path)
- `--private-root` -> `private_root` (Path)
- `--force` -> `force` (flag default=False)

Request:

```json
{"argv":["psyq","import","--archive","inputs/external/psyq-4.7.zip"]}
```
