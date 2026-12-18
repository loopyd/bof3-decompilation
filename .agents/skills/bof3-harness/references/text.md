# text

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

## coverage

account for complete extracted inputs and unresolved text coverage.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","coverage","--root","out/extracted","--strict"]}
```

## extract-corpus

export supported text layouts into a new destination tree.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","extract-corpus","--root","out/extracted","-o","out/text-export"]}
```

## analyze

describe original text allocations, commands and shared references.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","analyze","out/extracted/BIN/WORLD00/AREA000.EMI"]}
```

## prepare

prepare corpus search artifacts from extracted US archives.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","prepare","--root","out/extracted/BIN"]}
```

## index

list the text subfiles of an EMI archive and their classes.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","index","out/extracted/BIN/WORLD00/AREA000.EMI"]}
```

## extract

write one text block or raw-text instance as an editable JSON document.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","extract","out/extracted/BIN/WORLD00/AREA000.EMI","-o","out/text/AREA000.json"]}
```

## validate

check an edited dialogue text document.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","validate","out/text/AREA000.json"]}
```

## scan

latch candidate raw-text runs in every subfile (heuristic leads).

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","scan","out/extracted/BIN/WORLD00/AREA000.EMI","--json"]}
```

## probe

probe every subfile for text-bank structure.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","probe","out/extracted/BIN/WORLD00/AREA000.EMI","--round-trip"]}
```

## windows

build the classified-window registry.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","windows","--root","out/extracted/BIN"]}
```

## vocabulary

derive the readability vocabulary from the verified rows.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","vocabulary"]}
```

## readability

apply the readability rule to text (a calibration diagnostic).

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","readability","--text","Worker CTTTT"]}
```

## payloads

list the payloads the inventory identifies, per archive.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","payloads","--root","out/extracted/BIN"]}
```

## verify

round-trip every text subfile of a known class.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","verify"]}
```

## map

map text-versus-data roles across every archive (read-only).

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","map"]}
```

## build-index

build or check the retained corpus text index.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","build-index"]}
```

## search

search the retained corpus text index.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","search","--grep","spring"]}
```

## pack

repack an edited JSON document into a separate EMI output.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","pack","--original","out/extracted/BIN/WORLD00/AREA000.EMI","--text","out/text/AREA000.json","-o","out/text/AREA000.EMI"]}
```

## query

list, search or scan text; --class heuristic searches raw-text instances.

Owner: `harness.commands.text` entry `main` kind `passthrough`.

Fields:
- forwarded arguments.

Request:

```json
{"argv":["text","query","out/extracted/BIN/WORLD00/AREA000.EMI","--grep","McNeil"]}
```
