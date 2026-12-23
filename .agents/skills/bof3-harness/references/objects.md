# objects

Shared `ActionInput` / `ActionOutput` contract: [SKILL.md](../SKILL.md#invocation-contract).

Index original EMI archives. Export records, change edits.json and import into a fresh directory. Verify the candidate against the originals.

## build

build the objects component.

Owner: `harness.commands.objects` entry `build_main` kind `label`.

Fields:

Request:

```json
[{"objects build":{}}]
```

## index

index entries and supported AREA geometry.

Owner: `harness.commands.objects` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"objects index":{"arguments":["out/extracted","--json"],"decode_json":true}}]
```

## query

select an entry or mesh.

Owner: `harness.commands.objects` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"objects query":{"arguments":["out/extracted/BIN/WORLD00/AREA001.EMI","--object","0","--json"],"decode_json":true}}]
```

## export

export an editable object package.

Owner: `harness.commands.objects` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"objects export":{"arguments":["out/extracted/BIN/WORLD00/AREA001.EMI","--output","out/objects/package"]}}]
```

## import

rebuild archives from field edits.

Owner: `harness.commands.objects` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"objects import":{"arguments":["out/extracted/BIN/WORLD00/AREA001.EMI","--package","out/objects/package","--output","out/objects/rebuilt"]}}]
```

## verify

compare candidate archives with requested edits.

Owner: `harness.commands.objects` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"objects verify":{"arguments":["out/extracted/BIN/WORLD00/AREA001.EMI","--package","out/objects/package","--candidate","out/objects/rebuilt","--json"],"decode_json":true}}]
```

## package

export Rust sources and native headers.

Owner: `harness.commands.objects` entry `main` kind `passthrough`.

Fields:
- `arguments` (list[str], forwarded CLI arguments)

Request:

```json
[{"objects package":{"arguments":["out/objects-source.zip"]}}]
```
