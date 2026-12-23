# text

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

Index the original EMI. Extract one entry, edit bank JSON, validate, then pack against the same original and entry. Preserve control tokens and shared rows. Read the exported file for dialogue, stdout for status.

## build

build the text workspace.

Owner: `harness.commands.text` entry `build_main` kind `label`.

Fields:

Request:

```json
[{"text build":{}}]
```

## package

export Rust sources and build instructions.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"text package":{"arguments":["out/text/bof3-text-source.zip"]}}]
```

## coverage

account for complete extracted inputs and unresolved text coverage.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"text coverage":{"arguments":["--root","out/extracted","--strict"]}}]
```

## extract-corpus

export supported text layouts into a new destination tree.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"text extract-corpus":{"arguments":["--root","out/extracted","-o","out/text-export"]}}]
```

## analyze

describe original text allocations, commands and shared references.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"text analyze":{"arguments":["out/extracted/BIN/WORLD00/AREA000.EMI"]}}]
```

## prepare

prepare corpus search artifacts from extracted US archives.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"text prepare":{"arguments":["--root","out/extracted/BIN"]}}]
```

## index

list the text subfiles of an EMI archive and their classes.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"text index":{"arguments":["out/extracted/BIN/WORLD00/AREA000.EMI","--json"],"decode_json":true}}]
```

## extract

write one text block or raw-text instance as an editable JSON document.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"text extract":{"arguments":["out/extracted/BIN/WORLD00/AREA000.EMI","--entry","11","-o","out/text/AREA000.json"]}}]
```

## validate

check an edited dialogue text document.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"text validate":{"arguments":["out/text/AREA000.json","--json"],"decode_json":true}}]
```

## scan

latch candidate raw-text runs in every subfile (heuristic leads).

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"text scan":{"arguments":["out/extracted/BIN/WORLD00/AREA000.EMI","--json"],"decode_json":true}}]
```

## probe

probe every subfile for text-bank structure.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"text probe":{"arguments":["out/extracted/BIN/WORLD00/AREA000.EMI","--round-trip"]}}]
```

## windows

build the classified-window registry.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"text windows":{"arguments":["--root","out/extracted/BIN"]}}]
```

## vocabulary

derive the readability vocabulary from the verified rows.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"text vocabulary":{"arguments":[]}}]
```

## readability

apply the readability rule to text (a calibration diagnostic).

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"text readability":{"arguments":["--text","Worker CTTTT"]}}]
```

## payloads

list the payloads the inventory identifies, per archive.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"text payloads":{"arguments":["--root","out/extracted/BIN"]}}]
```

## verify

round-trip every text subfile of a known class.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"text verify":{"arguments":[]}}]
```

## map

map text-versus-data roles across every archive (read-only).

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"text map":{"arguments":[]}}]
```

## build-index

build or check the retained corpus text index.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"text build-index":{"arguments":[]}}]
```

## search

search the retained corpus text index.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"text search":{"arguments":["--grep","spring"]}}]
```

## pack

repack an edited JSON document into a separate EMI output.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"text pack":{"arguments":["--original","out/extracted/BIN/WORLD00/AREA000.EMI","--text","out/text/AREA000.json","--entry","11","-o","out/text/AREA000.EMI"]}}]
```

## query

list, search or scan text; --class heuristic searches raw-text instances.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"text query":{"arguments":["out/extracted/BIN/WORLD00/AREA000.EMI","--grep","McNeil"]}}]
```
