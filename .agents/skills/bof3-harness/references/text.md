# text

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## coverage

account for complete extracted inputs and unresolved text coverage.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `payloads`
- `root`
- `no_payloads`
- `strict`
- `no_readable`
- `vocabulary`
- `no_vocabulary`
- `verbose`
- `no_color`
- `json`

Request:

```json
[{"text coverage":{}}]
```

## extract-corpus

export supported text layouts into a new destination tree.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `output`
- `payloads`
- `root`
- `no_payloads`
- `no_readable`
- `vocabulary`
- `no_vocabulary`
- `verbose`
- `no_color`
- `json`

Request:

```json
[{"text extract-corpus":{}}]
```

## analyze

describe original text allocations, commands and shared references.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `payloads`
- `no_payloads`
- `no_readable`
- `vocabulary`
- `no_vocabulary`
- `verbose`
- `no_color`
- `json`

Request:

```json
[{"text analyze":{}}]
```

## prepare

prepare corpus search artifacts from extracted US archives.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `payloads`
- `root`
- `no_payloads`
- `targets`
- `no_readable`
- `out_dir`
- `vocabulary`
- `no_vocabulary`
- `verbose`
- `no_color`
- `json`

Request:

```json
[{"text prepare":{}}]
```

## index

list the text subfiles of an EMI archive and their classes.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `class`
- `payloads`
- `entry`
- `no_payloads`
- `no_readable`
- `vocabulary`
- `no_vocabulary`
- `verbose`
- `no_color`
- `json`

Request:

```json
[{"text index":{}}]
```

## extract

write one text block or raw-text instance as an editable JSON document.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `output`
- `payloads`
- `entry`
- `no_payloads`
- `layout`
- `no_readable`
- `class`
- `vocabulary`
- `latch`
- `no_vocabulary`
- `verbose`
- `no_color`
- `json`

Request:

```json
[{"text extract":{}}]
```

## validate

check an edited dialogue text document.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `commands`
- `payloads`
- `no_payloads`
- `no_readable`
- `vocabulary`
- `no_vocabulary`
- `verbose`
- `no_color`
- `json`

Request:

```json
[{"text validate":{}}]
```

## scan

latch candidate raw-text runs in every subfile (heuristic leads).

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `min_run`
- `payloads`
- `class`
- `no_payloads`
- `entry`
- `no_readable`
- `vocabulary`
- `windows`
- `no_vocabulary`
- `no_windows`
- `verbose`
- `no_color`
- `json`

Request:

```json
[{"text scan":{}}]
```

## probe

probe every subfile for text-bank structure.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `payloads`
- `round_trip`
- `no_payloads`
- `no_readable`
- `vocabulary`
- `no_vocabulary`
- `verbose`
- `no_color`
- `json`

Request:

```json
[{"text probe":{}}]
```

## windows

build the classified-window registry.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `payloads`
- `root`
- `no_payloads`
- `targets`
- `no_readable`
- `out`
- `json`
- `vocabulary`
- `no_vocabulary`
- `verbose`
- `no_color`

Request:

```json
[{"text windows":{}}]
```

## vocabulary

derive the readability vocabulary from the verified rows.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `index`
- `payloads`
- `no_payloads`
- `out`
- `no_readable`
- `vocabulary`
- `no_vocabulary`
- `verbose`
- `no_color`
- `json`

Request:

```json
[{"text vocabulary":{}}]
```

## readability

apply the readability rule to text (a calibration diagnostic).

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `payloads`
- `text`
- `index`
- `no_payloads`
- `no_readable`
- `vocabulary`
- `no_vocabulary`
- `verbose`
- `no_color`
- `json`

Request:

```json
[{"text readability":{}}]
```

## payloads

list the payloads the inventory identifies, per archive.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `payloads`
- `root`
- `no_payloads`
- `no_readable`
- `vocabulary`
- `no_vocabulary`
- `verbose`
- `no_color`
- `json`

Request:

```json
[{"text payloads":{}}]
```

## verify

round-trip every text subfile of a known class.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `payloads`
- `root`
- `no_payloads`
- `no_readable`
- `vocabulary`
- `no_vocabulary`
- `verbose`
- `no_color`
- `json`

Request:

```json
[{"text verify":{}}]
```

## map

map text-versus-data roles across every archive (read-only).

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `payloads`
- `root`
- `no_payloads`
- `out`
- `no_readable`
- `windows`
- `no_windows`
- `vocabulary`
- `no_vocabulary`
- `verbose`
- `no_color`
- `json`

Request:

```json
[{"text map":{}}]
```

## build-index

build or check the retained corpus text index.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `payloads`
- `root`
- `no_payloads`
- `out`
- `check`
- `no_readable`
- `force`
- `vocabulary`
- `no_vocabulary`
- `windows`
- `no_windows`
- `verbose`
- `no_color`
- `json`

Request:

```json
[{"text build-index":{}}]
```

## search

search the retained corpus text index.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `index`
- `payloads`
- `no_payloads`
- `root`
- `grep`
- `no_readable`
- `ignore_case`
- `vocabulary`
- `class`
- `no_vocabulary`
- `script`
- `verbose`
- `language`
- `no_color`
- `entry`
- `json`
- `archive`
- `limit`
- `match_offset`
- `windows`
- `no_windows`
- `verify_entries`

Request:

```json
[{"text search":{}}]
```

## pack

repack an edited JSON document into a separate EMI output.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `original`
- `text`
- `output`
- `payloads`
- `no_payloads`
- `no_readable`
- `entry`
- `vocabulary`
- `class`
- `no_vocabulary`
- `latch`
- `verbose`
- `no_color`
- `json`

Request:

```json
[{"text pack":{}}]
```

## query

list, search or scan text; --class heuristic searches raw-text instances.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `entry`
- `payloads`
- `class`
- `no_payloads`
- `grep`
- `no_readable`
- `ignore_case`
- `vocabulary`
- `commands`
- `no_vocabulary`
- `match_offset`
- `verbose`
- `no_color`
- `windows`
- `json`
- `no_windows`

Request:

```json
[{"text query":{}}]
```
